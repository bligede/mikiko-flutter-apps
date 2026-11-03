"""Check right=choose, left=back, SW=measure plus count persistence and idle.

--read-sensor performs exactly one full sensor measurement, retained in NVS.
No ACK is sent. Temporary count changes are restored, including on test failure.
"""
import argparse,json,re,subprocess,sys,time
from pathlib import Path
import serial


def main(default_skip_idle=False):
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port',required=True)
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--read-sensor',action='store_true')
    parser.add_argument('--skip-idle',action='store_true',default=default_skip_idle)
    parser.add_argument('--esptool',type=Path,default=Path.home()/'.platformio/packages/tool-esptoolpy/esptool.py')
    args=parser.parse_args();log=[];checks=[];report={'ack_sent':False,'sensor_record':None}
    link=serial.Serial();link.port=args.port;link.baudrate=115200;link.timeout=.1;link.dtr=False;link.rts=False
    def receive(seconds):
        raw=bytearray();end=time.monotonic()+seconds
        while time.monotonic()<end:raw.extend(link.read(max(1,link.in_waiting)))
        text=raw.decode(errors='replace');log.append(text);return text
    def command(value,seconds=.3):
        log.append('\nHOST_COMMAND '+repr(value)+'\n');link.write(value.encode());link.flush();return receive(seconds)
    def check(test,label):
        if not test:raise AssertionError(label)
        checks.append(label);print('PASS '+label,flush=True)
    def state(text):
        rows=re.findall(r'UI_RENDER_BEGIN count=\d+ page=(\w+) focus=(\d+) plot_index=(\d+) result_tab=(\d+) plot_count=(\d+) draft_count=(\d+) setup_confirmed=(\d+)',text)
        if not rows:raise AssertionError('No UI state trace')
        page,focus,plot,tab,count,draft,setup=rows[-1]
        return dict(page=page,focus=int(focus),plot=int(plot),tab=int(tab),count=int(count),draft=int(draft),setup=int(setup))
    def queue(text):return int(re.search(r'OUTBOX count=(\d+) storage_ok=1',text)[1])
    def sw_ignored(label):
        text=command('s');check('UI_CLICK' in text and 'action=0' in text and 'MEASUREMENT_START' not in text,label)
    def restart():
        link.close();result=subprocess.run([sys.executable,str(args.esptool),'--chip','esp32c3','--port',args.port,
            '--before','default_reset','--after','hard_reset','read_mac'],capture_output=True,text=True,timeout=20)
        log.append(result.stdout+result.stderr);check(result.returncode==0,'restart without flash erase')
        end=time.monotonic()+10
        while True:
            try:link.open();break
            except serial.SerialException:
                if time.monotonic()>end:raise
                time.sleep(.3)
        receive(2.5)
    def go_count():
        current=state(command('d'))
        for _ in range(8):
            if current['page']=='jumlah_demplot':return current
            current=state(command('<'))
        raise AssertionError('Cannot safely reach count page')
    try:
        link.open();receive(.4);cfg=command('c')
        version=re.search(r'kFirmwareVersion\[\] = "([^"]+)"',(Path(__file__).resolve().parents[1]/'include/config.h').read_text())[1]
        check('v'+version in cfg and 'Modbus baud=4800 slave=1 fn=03' in cfg,'current control firmware and sensor settings respond')
        before=queue(cfg);report['outbox_before']=before
        check(not args.read_sensor or before<8,'space available for optional measurement')
        current=go_count();original=current['draft'];report['original_count']=original
        sw_ignored('SW does not save count')
        capacity=int(re.search(r'capacity=(\d+)',cfg)[1])
        temporary=state(command('-' if original<capacity else '+'))['draft']
        saved=command('>');s=state(saved)
        check('PLOT_COUNT_SAVED' in saved and s['page']=='demplot','right saves count and opens plot picker')
        sw_ignored('SW does not select a plot')
        while s['plot']!=0:s=state(command('+'))
        last=state(command('-'));check(last['plot']==temporary-1,'up moves to previous plot and wraps')
        first=state(command('+'));check(first['plot']==0,'down moves to next plot and wraps')
        selected=command('>');s=state(selected)
        check(s['page']=='siap' and s['setup']==1 and 'MEASUREMENT_START' not in selected,'right confirms plot without measuring')
        mode=command('>');check('MEASUREMENT_START' not in mode and state(mode)['page']=='siap','right on mode does not start measurement')
        command('+');command('>');command('-');command('>') # choose NPK, then full; no measurement
        if args.read_sensor:
            command('-') # Focus the device-menu row; SW still measures selected full mode.
            text=command('s',5);rows=[]
            for line in text.splitlines():
                try:item=json.loads(line)
                except ValueError:continue
                if item.get('type') in ('soil_measurement','soil_error','npk_measurement','npk_error'):rows.append(item)
            check(len(rows)==1 and rows[0]['type']=='soil_measurement','SW starts exactly one full measurement from SIAP')
            record=rows[0];report['sensor_record']=record
            check(record['plot_id']=='Zona A' and record['durable'] and record['quality']=='profile_unverified','measurement preserves selected plot, RAW quality and durable storage')
            sw_ignored('SW on result does not select a menu or measure')
            check(state(command('+'))['tab']==1 and state(command('-'))['tab']==0,'up/down switches result pages')
            menu=command('>');check(state(menu)['page']=='menu_hasil','right opens result actions')
            sw_ignored('SW does not activate result menu items')
            retry=command('>');check(state(retry)['page']=='siap' and 'MEASUREMENT_START' not in retry,'right selects retry preparation without reading')
        # Device menu remains reachable before a measurement and with a full queue.
        current=state(command('d'))
        while current['focus']!=2:current=state(command('+'))
        check(state(command('>'))['page']=='menu_alat','right opens device menu')
        sw_ignored('SW does not choose a device-menu item')
        current=state(command('d'))
        while current['focus']!=0:current=state(command('-'))
        check(state(command('>'))['page']=='hasil','right opens last result')
        check(state(command('<'))['page']=='menu_alat','left returns from last result to device menu')
        command('+');check(state(command('>'))['page']=='antrean','right opens queued results')
        sw_ignored('SW does not export queued results')
        command('+');check(state(command('>'))['page']=='info','right selects queue detail')
        sw_ignored('SW does not change info page')
        check(state(command('>'))['page']=='baterai','right opens battery details')
        check(state(command('<'))['page']=='info','left returns from battery to info')
        check(state(command('<'))['page']=='antrean','left returns from info to queue')
        check(state(command('<'))['page']=='menu_alat','left returns from queue to device menu')
        check(state(command('<'))['page']=='siap','left returns from device menu to SIAP')
        check(state(command('<'))['page']=='demplot','left returns from SIAP to plots')
        check(state(command('<'))['page']=='jumlah_demplot','left returns from plots to count')
        restart();s=state(command('d'))
        check(s['page']=='jumlah_demplot' and s['draft']==temporary and s['setup']==0,'saved count survives restart and requires confirmation')
        while s['draft']!=original:s=state(command('+' if s['draft']>original else '-'))
        check('PLOT_COUNT_SAVED' in command('>'),'original count restored with right')
        restart();s=state(command('d'));check(s['draft']==original and s['page']=='jumlah_demplot','original count restored after second restart')
        if not args.skip_idle:
            text='';end=time.monotonic()+68;next_poll=time.monotonic()+8
            while time.monotonic()<end:
                text+=receive(.3);entry=re.search(r'IDLE_ENTER idle_ms=(\d+) page=jumlah_demplot',text)
                if entry:break
                if time.monotonic()>next_poll:text+=command('c');next_poll=time.monotonic()+8
            else:raise AssertionError('No idle face; keep joystick centered and SW released')
            report['idle_entry_ms']=int(entry[1]);check(60000<=int(entry[1])<60500,'robot face starts at the real one-minute boundary')
            receive(2);wake=command('>')
            check('wake_only=1' in wake and 'PLOT_COUNT_SAVED' not in wake and state(wake)['page']=='jumlah_demplot','first right input wakes only and does not choose')
            sw_ignored('SW on count remains inactive after wake')
        after=queue(command('c'));report['outbox_after']=after
        check(after==before+int(args.read_sensor),'previous queue retained plus only the requested new measurement')
        check(''.join(log).count('MEASUREMENT_START ')==int(args.read_sensor),'no measurement caused by right/menu/idle inputs')
        report['checks_passed']=checks;report['final_state']=state(command('d'));report['success']=True
    except Exception as error:
        report['error']=str(error)
        if link.is_open and 'original_count' in report:
            try:
                s=go_count()
                while s['draft']!=report['original_count']:s=state(command('+' if s['draft']>report['original_count'] else '-'))
                if 'PLOT_COUNT_SAVED' not in command('>'):raise RuntimeError('Recovery not saved')
                command('<');report['original_count_restored_after_failure']=True
            except Exception as cleanup:report['cleanup_error']=str(cleanup)
        raise
    finally:
        link.close();args.output.parent.mkdir(parents=True,exist_ok=True)
        args.output.write_text(''.join(log),encoding='utf-8')
        args.output.with_suffix('.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(json.dumps(report,indent=2),flush=True)


if __name__=='__main__':main()
