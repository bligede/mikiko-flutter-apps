import 'package:cloud_firestore/cloud_firestore.dart';

import '../models/soil_measurement.dart';

/// A device has its own Firebase identity. Pairing grants it access to this
/// account's farm catalog and immutable telemetry, without sharing the app token.
class SoilDeviceService {
  SoilDeviceService(this.ownerUid, {FirebaseFirestore? database})
      : database = database ?? FirebaseFirestore.instance;
  final String ownerUid;
  final FirebaseFirestore database;

  Stream<List<SoilMeasurement>> measurements() => database
      .collection('users/$ownerUid/deviceMeasurements')
      .orderBy('receivedAt', descending: true)
      .limit(300)
      .snapshots()
      .map((snapshot) => snapshot.docs.map((doc) {
            final data = doc.data();
            final received = data['receivedAt'];
            if (received is! Timestamp) {
              throw const FormatException(
                  'Waktu penerimaan sensor belum tersedia');
            }
            return SoilMeasurement.fromHardware(
                Map<String, dynamic>.from(data['payload'] as Map),
                receivedAt: received.toDate(),
                deviceUid: data['deviceUid'] as String);
          }).toList());

  Stream<QuerySnapshot<Map<String, dynamic>>> devices() => database
      .collection('soilDevices')
      .where('ownerUid', isEqualTo: ownerUid)
      .snapshots();

  Future<void> pair(String input) async {
    final code = input.replaceAll(RegExp(r'[\s-]'), '').toUpperCase();
    if (!RegExp(r'^[A-F0-9]{12}$').hasMatch(code)) {
      throw const FormatException('Masukkan 12 karakter kode dari layar alat.');
    }
    final pairing = database.collection('soilPairing').doc(code);
    final snapshot = await pairing.get(const GetOptions(source: Source.server));
    final data = snapshot.data();
    if (data == null || data['deviceUid'] is! String) {
      throw const FormatException('Kode tidak ditemukan. Periksa layar alat.');
    }
    final deviceUid = data['deviceUid'] as String;
    final batch = database.batch();
    batch.set(database.collection('soilDevices').doc(deviceUid), {
      'deviceUid': deviceUid,
      'ownerUid': ownerUid,
      'pairingCode': code,
      'pairedAt': FieldValue.serverTimestamp(),
    });
    // Rules require this one-use code to be consumed atomically with the claim.
    batch.delete(pairing);
    await batch.commit();
  }

  Future<void> unpair(String deviceUid) =>
      database.collection('soilDevices').doc(deviceUid).delete();
}
