const { before, beforeEach, after, test } = require('node:test');
const fs = require('node:fs');
const path = require('node:path');
const { initializeTestEnvironment, assertFails, assertSucceeds } = require('@firebase/rules-unit-testing');
const { doc, setDoc, getDoc, deleteDoc, serverTimestamp, writeBatch, collection, query, where, getDocs, Timestamp } = require('firebase/firestore');
let env;
before(async () => {
  env = await initializeTestEnvironment({ projectId: 'demo-mikiko-smart-farming', firestore: {
    host: '127.0.0.1', port: 8085,
    rules: fs.readFileSync(path.join(__dirname, '..', 'firestore.rules'), 'utf8'),
  }});
});
beforeEach(async () => { await env.clearFirestore(); });
after(async () => { await env.cleanup(); });
const record = () => ({ payload: { id: 'farm-a', name: 'Kebun Mikiko' }, mode: 'simulation', updatedAt: serverTimestamp() });
const code = 'ABCDEF123456';
async function seedBinding() {
  await env.withSecurityRulesDisabled(async context => {
    const db=context.firestore();
    await setDoc(doc(db,'soilDevices/device-a'),{deviceUid:'device-a',ownerUid:'owner-a',pairingCode:code,pairedAt:Timestamp.now()});
    await setDoc(doc(db,'users/owner-a/farms/farm-a'),record());
  });
}
const hardware = () => ({
  source:'soil_tester',deviceUid:'device-a',ownerUid:'owner-a',farmId:'farm-a',measurementId:'sample-a',
  payloadHash:'a'.repeat(64),receivedAt:serverTimestamp(),payload:{
    protocol_version:3,measurement_id:'sample-a',farm_id:'farm-a',plot_id:'demplot-01',plot_name:'Demplot 1',
    device_id:'soil-tester-01',firmware:'0.10.0',mode:'7in1',quality:'profile_unverified',profile_verified:false,
    clock_valid:false,timestamp:null,uptime_ms:1000,sequence:1,battery_mv:null,
    raw:{n:4,p:7,k:17,moisture:237,temperature:306,ec:106,ph:78},
  }
});
test('pairing requires one-use code consumed atomically and cannot be reclaimed',async()=>{
  const device=env.authenticatedContext('device-a').firestore();
  const owner=env.authenticatedContext('owner-a').firestore();
  const other=env.authenticatedContext('owner-b').firestore();
  await assertSucceeds(getDoc(doc(device,'soilDevices/device-a')));
  await assertSucceeds(setDoc(doc(device,`soilPairing/${code}`),{deviceUid:'device-a',createdAt:serverTimestamp()}));
  await assertFails(getDocs(collection(owner,'soilPairing')));
  const binding={deviceUid:'device-a',ownerUid:'owner-a',pairingCode:code,pairedAt:serverTimestamp()};
  await assertFails(setDoc(doc(owner,'soilDevices/device-a'),binding));
  const batch=writeBatch(owner);batch.set(doc(owner,'soilDevices/device-a'),binding);batch.delete(doc(owner,`soilPairing/${code}`));
  await assertSucceeds(batch.commit());
  await assertSucceeds(getDoc(doc(device,'soilDevices/device-a')));
  await assertFails(setDoc(doc(other,'soilDevices/device-a'),{...binding,ownerUid:'owner-b'}));
  await assertFails(getDoc(doc(other,'soilDevices/device-a')));
  await assertSucceeds(getDocs(query(collection(owner,'soilDevices'),where('ownerUid','==','owner-a'))));
});
test('expired pairing code and forged device identity cannot be claimed',async()=>{
  const device=env.authenticatedContext('device-a').firestore();
  await assertFails(setDoc(doc(device,`soilPairing/${code}`),{deviceUid:'device-b',createdAt:serverTimestamp()}));
  await env.withSecurityRulesDisabled(async context=>setDoc(doc(context.firestore(),`soilPairing/${code}`),{deviceUid:'device-a',createdAt:Timestamp.fromMillis(Date.now()-31*60000)}));
  const db=env.authenticatedContext('owner-a').firestore();
  const batch=writeBatch(db);batch.set(doc(db,'soilDevices/device-a'),{deviceUid:'device-a',ownerUid:'owner-a',pairingCode:code,pairedAt:serverTimestamp()});batch.delete(doc(db,`soilPairing/${code}`));
  await assertFails(batch.commit());
});
test('paired device reads owner farms but cannot edit them or access another account',async()=>{
  await seedBinding();const db=env.authenticatedContext('device-a').firestore();
  await assertSucceeds(getDocs(collection(db,'users/owner-a/farms')));
  await assertFails(setDoc(doc(db,'users/owner-a/farms/farm-a'),record()));
  await assertFails(getDocs(collection(db,'users/owner-b/farms')));
  await assertFails(getDocs(collection(db,'users/owner-a/soilMeasurements')));
});
test('device creates immutable RAW telemetry; phone cannot impersonate it',async()=>{
  await seedBinding();const db=env.authenticatedContext('device-a').firestore();
  const ref=doc(db,'users/owner-a/deviceMeasurements/sample-a');
  await assertSucceeds(setDoc(ref,hardware()));
  await assertSucceeds(getDoc(ref));
  await assertFails(setDoc(ref,hardware()));
  await assertFails(deleteDoc(ref));
  const owner=env.authenticatedContext('owner-a').firestore();
  await assertSucceeds(getDocs(query(collection(owner,'users/owner-a/deviceMeasurements'),where('farmId','==','farm-a'))));
  await assertFails(setDoc(doc(owner,'users/owner-a/deviceMeasurements/sample-b'),{...hardware(),measurementId:'sample-b'}));
});
test('forged farm, missing RAW fields, invalid units and revoked devices are denied',async()=>{
  await seedBinding();const db=env.authenticatedContext('device-a').firestore();
  const ref=doc(db,'users/owner-a/deviceMeasurements/sample-a');
  await assertFails(setDoc(ref,{...hardware(),farmId:'not-owned'}));
  const missing=hardware();delete missing.payload.raw.ph;await assertFails(setDoc(ref,missing));
  const scaled=hardware();scaled.payload.scaled={ph:7.8};await assertFails(setDoc(ref,scaled));
  const bad=hardware();bad.payload.raw.ph=65536;await assertFails(setDoc(ref,bad));
  const npk=hardware();npk.payload.mode='npk';Object.assign(npk.payload.raw,{moisture:null,temperature:null,ec:null,ph:null});
  await assertSucceeds(setDoc(ref,npk));
  await assertSucceeds(deleteDoc(doc(env.authenticatedContext('owner-a').firestore(),'soilDevices/device-a')));
  await assertFails(getDocs(collection(db,'users/owner-a/farms')));
  await assertFails(getDoc(ref));
});
test('firmware REST commit contract stores server time, rejects duplicates, and reads receipt hash',async()=>{
  await seedBinding();
  const {createMockUserToken}=require('@firebase/util');
  const token=createMockUserToken({sub:'device-a'},'demo-mikiko-smart-farming');
  const root='projects/demo-mikiko-smart-farming/databases/(default)/documents';
  const name=root+'/users/owner-a/deviceMeasurements/sample-a';
  function encode(v){
    if(v===null)return {nullValue:null};
    if(typeof v==='boolean')return {booleanValue:v};
    if(typeof v==='number')return Number.isInteger(v)?{integerValue:String(v)}:{doubleValue:v};
    if(typeof v==='string')return {stringValue:v};
    return {mapValue:{fields:Object.fromEntries(Object.entries(v).map(([k,v])=>[k,encode(v)]))}};
  }
  const data=hardware();delete data.receivedAt;
  const write={update:{name,fields:encode(data).mapValue.fields},currentDocument:{exists:false},updateTransforms:[{fieldPath:'receivedAt',setToServerValue:'REQUEST_TIME'}]};
  const headers={'Content-Type':'application/json',Authorization:'Bearer '+token};
  const url='http://127.0.0.1:8085/v1/'+root;
  const response=await fetch(url+':commit',{method:'POST',headers,body:JSON.stringify({writes:[write]})});
  const result=await response.json();
  require('node:assert/strict').equal(response.status,200,JSON.stringify(result));
  require('node:assert/strict').ok(result.writeResults[0].transformResults[0].timestampValue);
  const duplicate=await fetch(url+':commit',{method:'POST',headers,body:JSON.stringify({writes:[write]})});
  require('node:assert/strict').equal(duplicate.status,409);
  const receipt=await fetch('http://127.0.0.1:8085/v1/'+name,{headers});
  require('node:assert/strict').equal(receipt.status,200);
  require('node:assert/strict').equal((await receipt.json()).fields.payloadHash.stringValue,data.payloadHash);
});
test('verified profile requires complete physically bounded converted values',async()=>{
  await seedBinding();const db=env.authenticatedContext('device-a').firestore();
  const ref=doc(db,'users/owner-a/deviceMeasurements/sample-a');
  const data=hardware();data.payload.profile_verified=true;data.payload.quality='sensor_read';
  data.payload.scaled={n:4,p:7,k:17,moisture:23.7,temperature:30.6,ec:106,ph:78};
  await assertFails(setDoc(ref,data));
  data.payload.scaled.ph=7.8;await assertSucceeds(setDoc(ref,data));
});
test('authenticated owner can create, read, update and delete own farm', async () => {
  const db = env.authenticatedContext('owner-a').firestore();
  const ref = doc(db, 'users/owner-a/farms/farm-a');
  await assertSucceeds(setDoc(ref, record()));
  await assertSucceeds(getDoc(ref));
  await assertSucceeds(setDoc(ref, { ...record(), payload: { name: 'Blok B' } }));
  await assertSucceeds(deleteDoc(ref));
});
test('another user cannot read or write owner data', async () => {
  const db = env.authenticatedContext('owner-b').firestore();
  const ref = doc(db, 'users/owner-a/farms/farm-a');
  await assertFails(setDoc(ref, record()));
  await assertFails(getDoc(ref));
});
test('signed-out client cannot access app data', async () => {
  const ref = doc(env.unauthenticatedContext().firestore(), 'users/owner-a/farms/farm-a');
  await assertFails(setDoc(ref, record()));
  await assertFails(getDoc(ref));
});
test('client cannot claim simulated data came from physical hardware', async () => {
  const ref = doc(env.authenticatedContext('owner-a').firestore(), 'users/owner-a/soilMeasurements/one');
  await assertFails(setDoc(ref, { ...record(), mode: 'hardware' }));
});
test('device telemetry and unknown collections remain denied', async () => {
  const db = env.authenticatedContext('owner-a').firestore();
  await assertFails(setDoc(doc(db, 'devices/node-01'), record()));
  await assertFails(setDoc(doc(db, 'users/owner-a/admin/config'), record()));
});
test('record requires payload map and server timestamp', async () => {
  const ref = doc(env.authenticatedContext('owner-a').firestore(), 'users/owner-a/tasks/task-1');
  await assertFails(setDoc(ref, { ...record(), payload: 'invalid' }));
  await assertFails(setDoc(ref, { ...record(), updatedAt: new Date(0) }));
  await assertFails(setDoc(ref, { ...record(), admin: true }));
});
test('leaf assessments are private and cannot impersonate sensor simulation', async () => {
  const db = env.authenticatedContext('owner-a').firestore();
  const ref = doc(db, 'users/owner-a/leafReports/leaf-one');
  await assertSucceeds(setDoc(ref, { ...record(), mode: 'assessment' }));
  await assertSucceeds(getDoc(ref));
  await assertFails(setDoc(ref, record()));
  await assertFails(getDoc(doc(env.authenticatedContext('owner-b').firestore(), 'users/owner-a/leafReports/leaf-one')));
  await assertFails(getDoc(doc(env.unauthenticatedContext().firestore(), 'users/owner-a/leafReports/leaf-one')));
});
