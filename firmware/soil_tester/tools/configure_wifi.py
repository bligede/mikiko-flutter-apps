"""Provision Wi-Fi over local USB. Passwords are never printed or written to files.

Run only when ready to CONNECT the device to the chosen network.
The credentials are saved in the ESP32's private NVS, outside firmware binaries.
"""
import argparse
import getpass
import json
import time
import serial


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', required=True)
    parser.add_argument('--ssid', required=True)
    args = parser.parse_args()
    password = getpass.getpass('Password Wi-Fi (input tersembunyi): ')
    if not 1 <= len(args.ssid.encode('utf-8')) <= 32:
        parser.error('SSID harus 1–32 byte.')
    length = len(password.encode('utf-8'))
    if length and not (8 <= length <= 63 or (length == 64 and all(c in '0123456789abcdefABCDEF' for c in password))):
        parser.error('Password harus 8–63 byte atau 64 digit heksadesimal.')
    command = 'NET ' + json.dumps({'ssid': args.ssid, 'password': password}, ensure_ascii=False, separators=(',', ':')) + '\n'
    if len(command.encode('utf-8')) >= 254:
        parser.error('Konfigurasi terlalu panjang untuk protokol USB.')
    with serial.Serial(port=None, baudrate=115200, timeout=0.2) as port:
        port.dtr = port.rts = False
        port.port = args.port
        port.open()
        port.reset_input_buffer()
        port.write(command.encode('utf-8'))
        command = password = ''
        deadline = time.monotonic() + 8
        while time.monotonic() < deadline:
            line = port.readline().decode('utf-8', errors='replace').strip()
            # Only print fixed protocol replies. Never echo serial input or
            # arbitrary lines: an older firmware might echo a command.
            if line == 'NETWORK_CONFIG_ACCEPTED':
                print('Konfigurasi diterima. Lihat status koneksi dan kode pemasangan pada TFT.')
                return
            if line == 'NETWORK_CONFIG_REJECTED':
                raise SystemExit('Konfigurasi ditolak. Periksa firmware dan format kredensial.')
        raise SystemExit('Belum ada konfirmasi USB. Periksa port dan firmware; jangan menganggap Wi-Fi sudah tersambung.')


if __name__ == '__main__':
    main()
