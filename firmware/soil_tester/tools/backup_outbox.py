"""Back up complete USB outbox records to JSON and CSV; never sends an ACK.

This is a local computer backup, not proof of delivery to Firebase.
"""
import argparse
import csv
from datetime import datetime,timezone
import hashlib
import json
import os
from pathlib import Path
import re
import time
import serial


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port',required=True)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    args.output.parent.mkdir(parents=True,exist_ok=True)
    if args.output.exists() or args.output.with_suffix('.csv').exists():
        raise FileExistsError('Choose a new backup filename; existing backup retained')
    link=serial.Serial();link.port=args.port;link.baudrate=115200;link.timeout=.1;link.dtr=False;link.rts=False
    log=[]
    def receive(seconds):
        data=bytearray();deadline=time.monotonic()+seconds
        while time.monotonic()<deadline:data.extend(link.read(max(1,link.in_waiting)))
        result=data.decode('utf-8',errors='replace');log.append(result);return result
    def command(value,seconds=.4):
        log.append('\nHOST_COMMAND '+repr(value)+'\n');link.write(value.encode());link.flush();return receive(seconds)
    try:
        link.open();receive(.3);before=command('c');command('d')
        exported=command('q',3);items=[]
        for line in exported.splitlines():
            try:items.append(json.loads(line))
            except ValueError:pass
        begin=[r for r in items if r.get('type')=='outbox_begin']
        end=[r for r in items if r.get('type')=='outbox_end']
        records=[r for r in items if r.get('type') in ('soil_measurement','npk_measurement')]
        if len(begin)!=1 or len(end)!=1 or len(records)!=begin[0]['count']:
            raise RuntimeError('Incomplete export; no records acknowledged or removed')
        if len({r['measurement_id'] for r in records})!=len(records):raise RuntimeError('Duplicate export IDs')
        payload={'backup_schema':1,'exported_at_utc':datetime.now(timezone.utc).isoformat(),
                 'source_port':args.port,'destination':'local computer backup; Firebase delivery not verified',
                 'acknowledgements_sent':False,'count':len(records),'records':records}
        text=json.dumps(payload,indent=2)+'\n'
        with args.output.open('x',encoding='utf-8') as file:
            file.write(text);file.flush();os.fsync(file.fileno())
        if json.loads(args.output.read_text())!=payload:raise RuntimeError('Backup read-back mismatch')
        csv_path=args.output.with_suffix('.csv')
        names=['measurement_id','farm_id','plot_id','plot_name','firmware_version','mode','quality',
               'n_raw','p_raw','k_raw','moisture_raw','temperature_raw','ec_raw','ph_raw','uptime_ms']
        with csv_path.open('x',encoding='utf-8-sig',newline='') as file:
            writer=csv.DictWriter(file,fieldnames=names);writer.writeheader()
            for r in records:
                row={k:r.get(k) for k in names if not k.endswith('_raw')}
                row.update({k+'_raw':r.get('raw',{}).get(k) for k in ['n','p','k','moisture','temperature','ec','ph']})
                writer.writerow(row)
            file.flush();os.fsync(file.fileno())
        tail=receive(8)
        if 'EXPORT_TIMEOUT' not in exported+tail:raise RuntimeError('No end of ACK wait observed')
        after=command('c')
        count_before=re.search(r'OUTBOX count=\d+ storage_ok=\d+',before)[0]
        count_after=re.search(r'OUTBOX count=\d+ storage_ok=\d+',after)[0]
        if count_before!=count_after:raise RuntimeError('Outbox changed during backup')
        print(json.dumps({'count':len(records),'json':str(args.output),'csv':str(csv_path),
            'sha256':hashlib.sha256(args.output.read_bytes()).hexdigest(),'queue_retained':True,
            'outbox':count_after,'acknowledgements_sent':False},indent=2))
    finally:
        link.close();args.output.with_suffix('.serial.log').write_text(''.join(log),encoding='utf-8')


if __name__=='__main__':main()
