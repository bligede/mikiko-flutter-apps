"""Package source and built binaries; never include private config_local.h."""

from datetime import datetime, timezone
import hashlib
import json
from pathlib import Path
import re
import shutil
from zipfile import ZipFile, ZIP_DEFLATED


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    root = Path(__file__).resolve().parents[1]
    version = re.search(r'kFirmwareVersion\[\] = "([^"]+)"',
                        (root / "include/config.h").read_text(encoding="utf-8"))[1]
    dist = root / "dist"
    dist.mkdir(exist_ok=True)
    sources = [root / "README.md", root / "platformio.ini", root / ".gitignore"]
    for folder, suffixes in (("include", (".h",)), ("src", (".cpp",)),
                             ("tests", (".h", ".cpp")), ("tools", (".py",)),
                             ("docs", (".pdf", ".md", ".txt"))):
        sources += sorted(p for p in (root / folder).rglob("*")
                          if p.suffix in suffixes and p.name != "config_local.h")
    kit = root / "MIKIKO_Soil_Tester_UIUX_v0_1"
    if kit.is_dir():
        sources += sorted(p for p in kit.rglob("*") if p.suffix in (".json", ".md", ".png", ".svg"))
    relevant = [root / "platformio.ini"] + list((root / "src").glob("*.cpp"))
    relevant += list((root / "include").glob("*.h"))
    relevant = [p for p in relevant if ".example." not in p.name]
    latest_source = max(p.stat().st_mtime for p in relevant)
    artifacts = []
    sizes = {}
    for env in ("esp32c3", "esp32c3_battery", "esp32dev"):
        build = root / ".pio/build" / env
        application = build / "firmware.bin"
        if not application.is_file() or application.stat().st_mtime < latest_source:
            raise SystemExit(f"Build current sources first: pio run -e {env}")
        target = dist / env
        target.mkdir(exist_ok=True)
        for name in ("firmware.bin", "bootloader.bin", "partitions.bin"):
            path = target / name
            shutil.copy2(build / name, path)
            artifacts.append(path)
        sizes[env] = application.stat().st_size
    local_config = (root / "include/config_local.h").is_file()
    verification = {}
    upload_report = dist / "UPLOAD-RESULT-esp32c3-battery.json"
    if upload_report.is_file():
        report = json.loads(upload_report.read_text(encoding="utf-8"))
        if report.get("sha256") == sha256(dist / "esp32c3_battery/firmware.bin"):
            verification["esp32c3_battery"] = {
                key: report.get(key) for key in ("upload_success", "flash_hash_verified",
                    "serial_config_response_verified", "display_visual_confirmed", "measurement_status",
                    "modbus", "successful_sensor_register_read_verified",
                    "successful_soil_reading_verified", "sensor_register_units_verified",
                    "plot_setup_checks_passed", "plot_count_persistence_verified",
                    "queued_records_retained", "idle_count_wake_only_verified", "runtime_plot_count",
                    "controls_verified", "right_select_never_measures_verified", "sw_measure_only_verified",
                    "physical_controls_confirmed_by_user")}
    preview = dist / "ui-preview/MIKIKO-TFT-preview.png"
    if preview.is_file():
        preview_copy = dist / f"MIKIKO-TFT-v{version}-preview.png"
        shutil.copy2(preview, preview_copy)
        artifacts.append(preview_copy)
    comparison = dist / "ui-preview/MIKIKO-Field-Light-comparison.png"
    if comparison.is_file():
        comparison_copy = dist / f"MIKIKO-TFT-v{version}-comparison.png"
        shutil.copy2(comparison, comparison_copy)
        artifacts.append(comparison_copy)
    robot_gif = dist / "ui-preview/MIKIKO-Robot-Face.gif"
    if robot_gif.is_file():
        robot_copy = dist / f"MIKIKO-Robot-Face-v{version}.gif"
        shutil.copy2(robot_gif, robot_copy)
        artifacts.append(robot_copy)
    metadata = {
        "firmware_version": version,
        "packaged_at_utc": datetime.now(timezone.utc).isoformat(),
        "targets": sizes,
        "display": "ILI9341 2.2 inch, 320x240 landscape, write-only SPI 20 MHz",
        "visual_design": "Field Light from MIKIKO_Soil_Tester_UIUX_v0_1; generated Vera font masks and supplied 16px icons",
        "rendering": "No full-screen framebuffer; partial focus/battery redraw; fonts/icons in flash",
        "idle_robot": "60 seconds without UI input; cyan animated face; first input wakes only; 23,936 bytes for two 4-color face buffers",
        "controller": "HW-504 3.3V; up/down navigates or adjusts count, left backs, right selects and confirms count/plot/mode/menu; SW starts measurement only on SIAP after count and plot confirmation",
        "plot_catalog": "Paired owner's Firebase farms (max 24); garden selection precedes count 1-26; stable demplot-01..26 per farm",
        "typography_pixels": {"small": 11, "body": 13, "label": 15, "brand": 13, "title": 20, "value": 28, "count": 48},
        "result_pages": "NPK 1/2 + environment 2/2 for full reads; single page for NPK; RAW retained until profile verified",
        "outbox": "8 records in NVS; immutable owner sidecar; dequeue only after confirmed Firebase commit/matching payload hash or explicit USB ACK; legacy unowned records retained",
        "cloud": {"project_id": "mikiko-smart-farming-q9n33a", "transport": "verified TLS / Firestore REST / per-device Firebase Auth", "credentials": "USB provisioning into device NVS; no Wi-Fi password or admin credentials in release", "physical_network_test": "pending user-scheduled Wi-Fi test; do not infer from build"},
        "battery_esp32c3_gpio": {"a08007_signal": 3, "tft_cs": 8, "tft_dc": 10,
                               "cs_pullup_ohms": 4600, "battery_calibration_ppm": 982277},
        "default_esp32c3_gpio": {"rs485_rx": 4, "rs485_tx": 5, "rs485_direction": 6,
                        "joystick_sw": 7, "joystick_vrx": 0, "joystick_vry": 1,
                        "tft_sck": 20, "tft_mosi": 21,
                        "tft_cs": 10, "tft_dc": 3, "tft_reset": -1},
        "tft_reset_wiring_c3": "Tie TFT RESET to 3.3V; -1 means software reset. Do not connect RESET to GPIO20.",
        "hardware_verification_by_target": verification,
        "probe_model_confirmed": False,
        "probe_supply_user_report_v": [4.5, 30],
        "sensor_profile": "local override (not archived)" if local_config else "unverified example; RAW only",
        "local_config_excluded": True,
        "electrical_note": "Standard 5V MAX485 RO needs 5V-to-3.3V level conversion before ESP32 RX.",
        "flash_note": "firmware.bin is the application, not a merged flash image. Use PlatformIO upload.",
        "integration": "TFT + Wi-Fi + Firebase Auth / Firestore REST; one-use app pairing, cloud garden selection and immutable hardware measurements; physical network test pending",
        "sha256": {p.relative_to(dist).as_posix(): sha256(p) for p in artifacts},
    }
    info = dist / "BUILD-INFO.json"
    info.write_text(json.dumps(metadata, indent=2) + "\n", encoding="utf-8")
    artifacts.append(info)
    sums = dist / "SHA256SUMS.txt"
    sums.write_text("".join(f"{sha256(p)}  {p.relative_to(dist).as_posix()}\n"
                            for p in artifacts), encoding="utf-8")
    bundle = dist / f"MIKIKO-Soil-Tester-v{version}-HW504-TFT-ILI9341.zip"
    with ZipFile(bundle, "w", ZIP_DEFLATED) as archive:
        for path in sources + artifacts + [sums]:
            archive.write(path, "soil_tester/" + path.relative_to(root).as_posix())
    (dist / f"SHA256SUMS-v{version}.txt").write_text(
        sums.read_text(encoding="utf-8") + f"{sha256(bundle)}  {bundle.name}\n", encoding="utf-8")
    print(f"Bundle: {bundle.name} ({bundle.stat().st_size:,} bytes)")
    print(f"SHA256: {sha256(bundle)}")
    print("Private local configuration excluded. See per-target verification in BUILD-INFO.json.")


if __name__ == "__main__":
    main()
