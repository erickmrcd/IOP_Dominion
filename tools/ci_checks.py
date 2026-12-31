"""Checks shared by the CI workflow and local validation."""

import argparse
import json
from pathlib import Path
import re
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]


def esp32_profiles():
    config = subprocess.check_output(
        [sys.executable, "-m", "platformio", "project", "config", "--json-output"], cwd=ROOT
    )
    profiles = []
    native = set()
    for section, values in json.loads(config):
        if not section.startswith("env:"):
            continue
        name = section.removeprefix("env:")
        options = dict(values)
        platform = options.get("platform", "").split("@", 1)[0]
        if platform not in {"native", "espressif32"}:
            raise SystemExit(f"{name}: plataforma sin cobertura en CI ({platform}).")
        standards = [flag for flag in options.get("build_flags", []) if flag.startswith("-std=")]
        if not standards or standards[-1] not in {"-std=gnu++17", "-std=c++17"}:
            raise SystemExit(f"{name}: PlatformIO debe configurar C++17.")
        if platform == "espressif32":
            profiles.append(name)
        else:
            native.add(name)
    if not profiles or native != {"native_test", "native_field_test"}:
        raise SystemExit("Revisar la cobertura de entornos nativos y ESP32 en ci.yml.")
    print("\n".join(profiles))


def check_bluetooth():
    firmware = ROOT / "include/config/bluetooth_config.h"
    android = ROOT / "android/DominionControl/app/src/main/java/es/iop/dominion/control/Protocol.kt"
    for cpp_name, kotlin_name in (("kProtocolVersion", "VERSION"), ("kMaxFrameBytes", "MAX_FRAME")):
        cpp_pattern = rf"\b{cpp_name}\s*=\s*(\d+)\s*;"
        kotlin_pattern = rf"\bconst val {kotlin_name}\s*=\s*(\d+)\s*$"
        firmware_values = re.findall(cpp_pattern, firmware.read_text(encoding="utf-8"))
        android_values = re.findall(kotlin_pattern, android.read_text(encoding="utf-8"), re.MULTILINE)
        if len(firmware_values) != 1 or len(android_values) != 1 or firmware_values != android_values:
            raise SystemExit(f"Contrato Bluetooth incompatible o sin declarar ({cpp_name}, {kotlin_name}).")
        print(f"Bluetooth {kotlin_name} = {android_values[0]} en Android y firmware")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("check", choices=("esp32-profiles", "bluetooth"))
    if parser.parse_args().check == "esp32-profiles":
        esp32_profiles()
    else:
        check_bluetooth()
