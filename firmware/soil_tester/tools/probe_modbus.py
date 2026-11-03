"""Bounded read-only sensor discovery through firmware >= 0.8.1 USB diagnostics.

No sensor writes, broadcasts, measurement records, ACKs or NVS updates.
A valid exception establishes a replying Modbus endpoint, not a register map.
"""
import argparse
import itertools
import json
from pathlib import Path
import re
import time

import serial


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--baud", type=int, nargs="+", default=[9600, 4800, 19200, 2400, 38400, 1200, 57600, 115200],
                        choices=[1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200])
    parser.add_argument("--slave", type=int, nargs="+", default=[1], choices=range(1, 248))
    parser.add_argument("--parity", nargs="+", choices=["N", "E", "O"], default=["N"])
    parser.add_argument("--address", type=int, default=0)
    parser.add_argument("--count", type=int, default=1)
    parser.add_argument("--output", type=Path, required=True, help="Raw serial log; JSON summary is saved alongside")
    args = parser.parse_args()
    if not 0 <= args.address <= 65535 or not 1 <= args.count <= 7 or args.address + args.count > 65536:
        parser.error("Address/count exceed bounded read range")
    attempts = list(itertools.product(dict.fromkeys(args.baud), dict.fromkeys(args.slave), dict.fromkeys(args.parity)))
    if len(attempts) > 64:
        parser.error("At most 64 read-only requests per invocation; narrow the search")

    log = []
    report = {"sensor_settings_written": False, "bench_test": True, "requests": [], "found": False}
    link = serial.Serial()
    link.port, link.baudrate, link.timeout = args.port, 115200, 0.1
    link.dtr = link.rts = False

    def read(seconds):
        data = bytearray()
        until = time.monotonic() + seconds
        while time.monotonic() < until:
            data.extend(link.read(max(1, link.in_waiting)))
        text = data.decode("utf-8", errors="replace")
        log.append(text)
        return text

    def command(value, seconds):
        log.append("\nHOST_COMMAND " + repr(value) + "\n")
        link.write(value.encode("ascii"))
        link.flush()
        return read(seconds)

    args.output.parent.mkdir(parents=True, exist_ok=True)
    try:
        link.open()
        read(0.4)
        config = command("c", 0.5)
        version = re.search(r"MIKIKO Soil Tester v(\d+\.\d+\.\d+)", config)
        if not version or "PROBE baud slave register count" not in config:
            raise RuntimeError("Firmware does not advertise the read-only PROBE command")
        report["firmware"] = version[1]
        report["configuration_before"] = re.search(r"Modbus baud=.+", config)[0]
        command("d", 0.3)  # Wake-only or redraw; never starts a measurement.
        for baud, slave, parity in attempts:
            line = f"PROBE {baud} {slave} {args.address} {args.count} {parity}\n"
            text = command(line, 2.5)
            results = []
            for record in text.splitlines():
                try:
                    item = json.loads(record)
                except ValueError:
                    continue
                if item.get("type") == "modbus_probe":
                    results.append(item)
            if len(results) != 1:
                raise RuntimeError("Missing/ambiguous diagnostic response; stop instead of continuing")
            item = results[0]
            if (item.get("baud"), item.get("slave"), item.get("address"), item.get("count"), item.get("parity")) != (
                    baud, slave, args.address, args.count, parity):
                raise RuntimeError("Diagnostic response does not match request")
            report["requests"].append(item)
            print(json.dumps(item), flush=True)
            if not item.get("restored") or item.get("sensor_settings_written"):
                raise RuntimeError("Diagnostic violated its restore/read-only contract")
            if item.get("valid"):
                report["found"] = True
                break
        post = command("c", 0.5)
        report["configuration_after"] = re.search(r"Modbus baud=.+", post)[0]
        if report["configuration_after"] != report["configuration_before"]:
            raise RuntimeError("Sensor configuration did not restore")
        report["outbox"] = re.search(r"OUTBOX count=\d+ storage_ok=\d+", post)[0]
    except Exception as error:
        report["error"] = str(error)
        raise
    finally:
        link.close()
        args.output.write_text("".join(log), encoding="utf-8")
        args.output.with_suffix(".json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"found": report["found"], "requests": len(report["requests"]), "log": str(args.output)}), flush=True)


if __name__ == "__main__":
    main()
