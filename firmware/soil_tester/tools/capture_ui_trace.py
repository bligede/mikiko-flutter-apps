"""Capture live UI/input/reset logs without changing outputs or taking readings.

Run with PlatformIO's Python, which already includes pyserial.
"""

import argparse
from pathlib import Path
import time

import serial


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default="COM3")
    parser.add_argument("--duration", type=float, default=90)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    stop_file = args.output.with_suffix(".stop")
    stop_file.unlink(missing_ok=True)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    start = time.monotonic()
    port = None
    last_input = 0
    last_status = 0
    with args.output.open("w", encoding="utf-8", buffering=1) as log:
        def event(value):
            log.write(f"\nHOST {time.monotonic() - start:.1f}s {value}\n")

        try:
            while time.monotonic() - start < args.duration and not stop_file.exists():
                if port is None:
                    try:
                        port = serial.Serial(port=None, baudrate=115200,
                                             timeout=0.1, write_timeout=1)
                        port.port = args.port
                        port.dtr = False
                        port.rts = False
                        port.open()
                        event("SERIAL_CONNECTED " + args.port)
                        port.write(b"c\nj\n")
                        last_status = last_input = time.monotonic()
                    except serial.SerialException as error:
                        event("SERIAL_RECONNECT_WAIT " + str(error))
                        if port:
                            port.close()
                        port = None
                        time.sleep(0.5)
                        continue
                try:
                    data = port.read(port.in_waiting or 1)
                    if data:
                        log.write(data.decode("utf-8", errors="replace"))
                    now = time.monotonic()
                    if now - last_status >= 5:
                        port.write(b"c\n")
                        last_status = now
                    if now - last_input >= 1:
                        port.write(b"j\n")
                        last_input = now
                except (serial.SerialException, OSError) as error:
                    event("SERIAL_DISCONNECTED " + str(error))
                    port.close()
                    port = None
            event("CAPTURE_FINISHED")
        finally:
            if port:
                port.close()
    print(f"Saved UI capture: {args.output}", flush=True)


if __name__ == "__main__":
    main()
