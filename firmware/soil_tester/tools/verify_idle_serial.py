"""Check the real 60-second idle timeout and wake-only input over USB.

No sensor measurement or ACK is generated. --leave-face waits a second minute
and leaves the actual robot visible for physical review. Keep the stick neutral.
"""
import argparse
import json
from pathlib import Path
import re
import time
import serial


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port',required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--leave-face',action='store_true')
    args=parser.parse_args()
    log=[];checks=[];entries=[]
    link=serial.Serial();link.port=args.port;link.baudrate=115200
    link.timeout=.1;link.dtr=False;link.rts=False;link.open()
    def receive(seconds):
        result=bytearray();deadline=time.monotonic()+seconds
        while time.monotonic()<deadline: result.extend(link.read(max(1,link.in_waiting)))
        data=result.decode('utf-8',errors='replace');log.append(data);return data
    def command(value,seconds=.3):
        log.append('\nHOST_COMMAND '+repr(value)+'\n');link.write(value.encode());link.flush()
        return receive(seconds)
    def check(value,label):
        if not value: raise AssertionError(label)
        checks.append(label)
    def state(data):
        m=re.search(r'IDLE_FACE active=(\d+) idle_ms=(\d+) timeout_ms=60000 frames=(\d+)',data)
        if not m: raise AssertionError('Idle status missing from Serial c')
        return tuple(int(v) for v in m.groups())
    def wait_for_face():
        collected='';deadline=time.monotonic()+68;next_poll=time.monotonic()+8
        while time.monotonic()<deadline:
            collected+=receive(.3)
            match=re.search(r'IDLE_ENTER idle_ms=(\d+) page=(\w+) focus=(\d+) plot_index=(\d+)',collected)
            if match:
                entry={'idle_ms':int(match[1]),'page':match[2],'focus':int(match[3]),'plot_index':int(match[4])}
                check(60000<=entry['idle_ms']<60500,'idle enters at the real one-minute boundary')
                entries.append(entry);return
            if time.monotonic()>=next_poll:
                collected+=command('c');next_poll=time.monotonic()+8
        raise AssertionError('No idle face within 68 seconds; check held SW or deflected joystick')
    try:
        receive(1)
        initial=command('c')
        config=(Path(__file__).resolve().parents[1]/'include/config.h').read_text()
        version=re.search(r'kFirmwareVersion\[\] = "([^"]+)"',config)[1]
        check('v'+version in initial,'current idle firmware responds')
        command('d') # Wakes if already idle; otherwise resets last UI input.
        if 'page=jumlah_demplot' in command('c'):
            check('PLOT_COUNT_SAVED' in command('>'),'plot count confirmed before choosing a plot')
        check('page=demplot' in command('c'),'initial page is the demplot picker')
        check('page=siap' in command('>'),'prepare explicit UKUR focus to test accidental measurement prevention')
        command('d');wait_for_face();receive(3)
        active,_,frames=state(command('c'))
        check(active==1 and frames>=30,'robot remains active and advances at least 30 frames')
        command('b');command('ACK unknown-sleep-test\n')
        check(state(command('c'))[0]==1,'battery sampling, diagnostics and unknown ACK do not wake the face')
        wake=command('s')
        check('IDLE_WAKE' in wake and 'wake_only=1' in wake and 'MEASUREMENT_START' not in wake,
              'first select input wakes without starting a measurement')
        current=command('c')
        check('page=siap' in current and state(current)[0]==0,'previous ready page survives wake')
        moved=command('+')
        check('focus=3' in moved and 'MEASUREMENT_START' not in moved,'second input navigates normally')
        command('<')
        if args.leave_face:
            wait_for_face();receive(2)
            check(state(command('c'))[0]==1,'face left visible after a second full idle period')
    finally:
        link.close();args.output.parent.mkdir(parents=True,exist_ok=True)
        args.output.write_text(''.join(log),encoding='utf-8')
    summary={'checks_passed':checks,'idle_entries':entries,'display_visual_verified':False,
             'sensor_measurement_triggered':False,'face_left_visible':args.leave_face,'log':str(args.output)}
    args.output.with_suffix('.json').write_text(json.dumps(summary,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(summary,indent=2))


if __name__=='__main__': main()
