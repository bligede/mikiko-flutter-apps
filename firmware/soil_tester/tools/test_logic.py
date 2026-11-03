"""Run actual portable firmware headers on the host; no ESP32 is flashed."""

import argparse
import os
from pathlib import Path
import shutil
import subprocess


def run(args):
    subprocess.run([str(arg) for arg in args], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--llvm-bin", type=Path, help="Android NDK LLVM bin directory")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    output = root / "dist" / "host-tests"
    output.mkdir(parents=True, exist_ok=True)
    source = root / "tests" / "logic_test.cpp"
    flags = ["-std=c++11", "-Wall", "-Wextra", "-Werror", "-O1",
             "-I" + str(root / "tests" / "stubs"), "-I" + str(root / "include"),
             "-DMIKIKO_IGNORE_LOCAL_CONFIG=1", "-DMIKIKO_RS485_RX_PIN=4",
             "-DMIKIKO_RS485_TX_PIN=5", "-DMIKIKO_RS485_DIR_PIN=6",
             "-DMIKIKO_BUTTON_PIN=7", "-DCONFIG_IDF_TARGET_ESP32C3=1"]
    if os.name == "nt":
        llvm = args.llvm_bin
        if llvm is None:
            sdks = [Path(v) for key in ("ANDROID_SDK_ROOT", "ANDROID_HOME")
                    if (v := os.environ.get(key))]
            sdks += [root.parents[4] / ".tools" / "android-sdk",
                     Path.home() / "AppData" / "Local" / "Android" / "Sdk"]
            candidates = [directory for sdk in sdks
                          for directory in (sdk / "ndk").glob("*/toolchains/llvm/prebuilt/windows-x86_64/bin")]
            llvm = next((p for p in reversed(sorted(candidates))
                         if (p / "clang++.exe").is_file()), None)
        if llvm is None:
            parser.error("Pass --llvm-bin pointing to an installed Android NDK LLVM bin directory.")
    else:
        compiler = shutil.which("g++") or shutil.which("clang++")
        if not compiler:
            parser.error("Install g++ or clang++ to run host tests.")

    for profile in ("consecutive", "scattered", "joystick", "battery", "workflow", "idle", "probe", "plot_count", "cloud_identity"):
        source = root / "tests" / (profile + "_test.cpp" if profile in ("joystick", "battery", "workflow", "idle", "probe", "plot_count", "cloud_identity") else "logic_test.cpp")
        extra = (["-DMIKIKO_TEST_SCATTERED=1", "-include",
                  str(root / "include" / "config_scattered.example.h")]
                 if profile == "scattered" else [])
        executable = output / (profile + (".exe" if os.name == "nt" else ""))
        if os.name == "nt":
            obj = output / (profile + ".obj")
            run([llvm / "clang++.exe", "--target=x86_64-pc-windows-msvc",
                 "-ffreestanding", "-fno-exceptions", "-fno-rtti",
                 "-fno-stack-protector", "-DMIKIKO_HOST_FREESTANDING=1",
                 *flags, *extra, "-c", source, "-o", obj])
            run([llvm / "ld.lld.exe", "-flavor", "link", "/nodefaultlib",
                 "/entry:mainCRTStartup", "/subsystem:console",
                 "/out:" + str(executable), obj])
        else:
            run([compiler, *flags, *extra, source, "-o", executable])
        run([executable])
        detail = ("immutable owner stamps, legacy outbox isolation, reboot CRC and safe slot reuse"
                  if profile == "cloud_identity" else
                  "count/plot confirmation gates, bounded editing, restore, removed plot retry, result pages and empty catalog"
                  if profile == "plot_count" else
                  "read-only command bounds, known CRC, partial/corrupt frames, exceptions, noise and echo rejection"
                  if profile == "probe" else
                  "60-second idle boundary, wake-only input, rollover, busy/held input, face buffer guards and animation"
                  if profile == "idle" else
                  "plot confirmation, focus routing, identity snapshot, bounded outbox, ACK, reboot and corruption"
                  if profile == "workflow" else
                  "3012/7501 divider, calibration, invalid readings and warning boundaries"
                  if profile == "battery" else
                  "dead zones, debounce, held/diagonal input, calibration, orientation, rollover, navigation"
                  if profile == "joystick" else
                  "SW debounce, held button, rollover, signed temperature, map/scales, HW-504/TFT pins")
        print(f"PASS {profile}: {detail}", flush=True)

    # Wiring collisions and unsupported orientation must fail before flashing.
    compile_cmd = ([llvm / "clang++.exe", "--target=x86_64-pc-windows-msvc"]
                   if os.name == "nt" else [compiler])
    source = root / "tests/logic_test.cpp"
    for name, override, expected in (
        ("TFT/button collision", "-DMIKIKO_TFT_CS_PIN=7", "must use separate GPIO"),
        ("portrait layout", "-DMIKIKO_TFT_ROTATION=0", "requires landscape"),
        ("joystick/UART collision", "-DMIKIKO_JOYSTICK_X_PIN=4", "must use separate GPIO"),
        ("non-ADC joystick pin", "-DMIKIKO_JOYSTICK_X_PIN=11", "require ADC1 pins"),
    ):
        result = subprocess.run([str(v) for v in [*compile_cmd, *flags,
                                override, "-fsyntax-only", source]],
                                capture_output=True, text=True)
        if result.returncode == 0 or expected not in result.stderr:
            raise RuntimeError(f"Configuration guard failed for {name}: {result.stderr}")
        print(f"PASS rejects {name}", flush=True)

    run([*compile_cmd, *flags, "-DMIKIKO_RS485_AUTO_DIRECTION=1",
         "-fsyntax-only", source])
    print("PASS unused TFT reset and automatic-direction GPIO can both be -1", flush=True)

    run([*compile_cmd, *flags, "-DMIKIKO_PLOT_CATALOG=",
         "-fsyntax-only", root / "tests/workflow_test.cpp"])
    print("PASS explicitly empty plot catalog compiles", flush=True)

    battery_flags = ["-DMIKIKO_BATTERY_ENABLED=1", "-DMIKIKO_BATTERY_PIN=3",
                     "-DMIKIKO_TFT_CS_PIN=8", "-DMIKIKO_TFT_DC_PIN=10"]
    run([*compile_cmd, *flags, *battery_flags, "-fsyntax-only", source])
    print("PASS battery ADC3 with TFT CS8/DC10 has no pin collisions", flush=True)
    for name, overrides, expected in (
        ("battery/TFT collision", ["-DMIKIKO_BATTERY_ENABLED=1", "-DMIKIKO_BATTERY_PIN=3"], "must use separate GPIO"),
        ("battery strapping ADC2", ["-DMIKIKO_BATTERY_ENABLED=1", "-DMIKIKO_BATTERY_PIN=2"], "excluding strapping"),
        ("non-ADC battery GPIO", ["-DMIKIKO_BATTERY_ENABLED=1", "-DMIKIKO_BATTERY_PIN=8"], "Battery requires an ADC1"),
        ("zero battery divider", ["-DMIKIKO_BATTERY_LOWER_OHMS=0"], "divider resistors"),
    ):
        result = subprocess.run([str(v) for v in [*compile_cmd, *flags, *overrides,
                                "-fsyntax-only", source]], capture_output=True, text=True)
        if result.returncode == 0 or expected not in result.stderr:
            raise RuntimeError(f"Configuration guard failed for {name}: {result.stderr}")
        print(f"PASS rejects {name}", flush=True)


if __name__ == "__main__":
    main()
