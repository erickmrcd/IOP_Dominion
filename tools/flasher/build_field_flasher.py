"""Build on Windows x64, with PlatformIO and requirements.txt installed."""

import argparse
import datetime
import hashlib
import importlib.metadata
import json
import os
from pathlib import Path
import platform
import shutil
import struct
import subprocess
import sys
import zipfile

from field_flasher import PROFILE, POINT_IDS, SEGMENTS, validate_payload
from desktop_updates import ARCHIVE, EXECUTABLE, VERSION, version_key
from desktop_style import wordmark_path
from game_profiles import MODE_NAMES


ROOT = Path(__file__).resolve().parents[2]
TOOLS = Path(__file__).resolve().parent
WORK = ROOT / ".pio" / "field-flasher"
OUTPUT = ROOT / "dist" / "field-flasher"
NAME = Path(EXECUTABLE).stem


def run(*arguments, capture=False, env=None):
    result = subprocess.run(arguments, cwd=ROOT, check=True, env=env,
                            capture_output=capture, text=True, encoding="utf-8")
    return result.stdout if capture else None


def version_resource(path, version):
    numbers = (*version_key(version), 0)
    if max(numbers) > 65535:
        raise ValueError("Los componentes de la versión de Windows deben caber en 16 bits.")
    path.write_text(f"""VSVersionInfo(
  ffi=FixedFileInfo(filevers={numbers}, prodvers={numbers}, mask=63, flags=0,
                    OS=0x40004, fileType=1, subtype=0, date=(0, 0)),
  kids=[
    StringFileInfo([StringTable('040a04b0', [
      StringStruct('CompanyName', 'IOP Dominion'),
      StringStruct('FileDescription', 'IOP Dominion - Consola de campo'),
      StringStruct('FileVersion', {version!r}),
      StringStruct('InternalName', {NAME!r}),
      StringStruct('OriginalFilename', {EXECUTABLE!r}),
      StringStruct('ProductName', 'IOP Dominion'),
      StringStruct('ProductVersion', {version!r})
    ])]),
    VarFileInfo([VarStruct('Translation', [1034, 1200])])
  ]
)
""", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", default=VERSION, help="Versión del ejecutable Windows.")
    args = parser.parse_args()
    if platform.system() != "Windows" or struct.calcsize("P") != 8:
        raise SystemExit("Generar con Python de 64 bits en Windows.")
    WORK.mkdir(parents=True, exist_ok=True)
    OUTPUT.mkdir(parents=True, exist_ok=True)
    resource = WORK / "version-info.txt"
    version_resource(resource, args.version)
    # Keep this build independent of native-test cleaning and old PIO outputs.
    os.environ["PLATFORMIO_BUILD_DIR"] = str(WORK / "firmware-build")
    run(sys.executable, "-m", "platformio", "run", "-e", PROFILE)
    metadata = json.loads(run(sys.executable, "-m", "platformio", "project", "metadata",
                              "--environment", PROFILE, "--json-output", capture=True))[PROFILE]
    expected_defines = {"ARDUINO_ESP32_DEV", "IOP_NODE_ID=0", "IOP_ENABLE_BLUETOOTH=1",
                        "IOP_FIELD_PROFILE=1"}
    defines = set(metadata["defines"])
    if not expected_defines <= defines or any(
        item.startswith("IOP_MISSION_FIXED_ARMY=") and item != "IOP_MISSION_FIXED_ARMY=0"
        for item in defines
    ):
        raise ValueError("El perfil no es Dominio con identidad provisionada y Bluetooth.")
    images = metadata["extra"]["flash_images"] + [{
        "offset": metadata["extra"]["application_offset"],
        "path": str(Path(metadata["prog_path"]).with_suffix(".bin")),
    }]
    if [(item["offset"], Path(item["path"]).name) for item in images] != list(SEGMENTS):
        raise ValueError("El mapa de carga ha cambiado; revisar el flasheador antes de distribuir.")
    payload = WORK / "payload"
    payload.mkdir(exist_ok=True)
    table = Path(images[1]["path"]).read_bytes()
    if struct.unpack_from("<HBBII", table, 0) != (0x50AA, 1, 2, 0x9000, 0x5000):
        raise ValueError("La particion NVS ha cambiado; revisar la provision de identidad.")
    manifest = {
        "profile": PROFILE, "chip": "esp32", "identity": "nvs-v1",
        "point_ids": list(POINT_IDS), "default_mode": "CONQUEST_SUPERIORITY",
        "desktop_version": args.version,
        "board": "esp32dev", "flash_size": "4MB", "flash_mode": "dio",
        "flash_freq": "40m", "baud": 115200,
        "built_at_utc": datetime.datetime.now(datetime.timezone.utc).isoformat(),
        "images": [],
    }
    for item in images:
        source = Path(item["path"])
        target = payload / source.name
        shutil.copy2(source, target)
        data = target.read_bytes()
        manifest["images"].append({
            "offset": item["offset"], "file": target.name, "size": len(data),
            "sha256": hashlib.sha256(data).hexdigest(),
        })
    (payload / "manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    validate_payload(payload)
    build_env = os.environ.copy()
    build_env["PYINSTALLER_CONFIG_DIR"] = str(WORK / "pyinstaller-cache")
    run(sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean", "--onefile",
        "--windowed", "--name", NAME, "--distpath", str(OUTPUT),
        "--workpath", str(WORK / "build"), "--specpath", str(WORK),
        "--version-file", str(resource), "--icon", str(TOOLS / "dominion.ico"),
        "--add-data", f"{TOOLS / 'dominion.ico'};.", "--add-data", f"{wordmark_path()};.",
        "--add-data", f"{payload};payload", "--collect-all", "esptool",
        "--hidden-import", "serial.tools.list_ports_windows",
        "--collect-all", "esp_idf_nvs_partition_gen",
        "--exclude-module", "IPython", "--exclude-module", "numpy",
        "--exclude-module", "matplotlib", "--exclude-module", "scipy",
        str(TOOLS / "field_flasher.py"), env=build_env)
    executable = OUTPUT / EXECUTABLE
    # Test the frozen program itself, without opening any serial port.
    report = WORK / "self-check.json"
    if report.exists():
        report.unlink()
    run(str(executable), "--self-check", "--report", str(report))
    check = json.loads(report.read_text(encoding="utf-8"))
    if (check["profile"] != PROFILE or check["images"] != 4
            or check["desktop_version"] != args.version or check["modes"] != list(MODE_NAMES)):
        raise ValueError("El ejecutable no supera su comprobacion interna.")
    run(str(executable), "--esptool-log", str(WORK / "esptool-image-check.log"),
        "--chip", "esp32", "image_info", str(payload / "firmware.bin"))
    run(str(executable), "--smoke-gui")
    shutil.copy2(TOOLS / "LEEME.txt", OUTPUT / "LEEME.txt")
    shutil.copy2(payload / "manifest.json", OUTPUT / "firmware-manifest.json")
    checksum = hashlib.sha256(executable.read_bytes()).hexdigest()
    (OUTPUT / "SHA256SUMS.txt").write_text(f"{checksum}  {executable.name}\n", encoding="utf-8")
    # Include the flasher source and the Python source of GPL esptool with its
    # licence. Other bundled packages' licence files accompany the ZIP too.
    source_dir = OUTPUT / "source"
    source_dir.mkdir(exist_ok=True)
    for filename in ("field_flasher.py", "desktop_ui.py", "desktop_style.py", "profile_editor.py", "game_profiles.py",
                     "desktop_updates.py", "dominion.ico", "build_field_flasher.py", "requirements.txt"):
        shutil.copy2(TOOLS / filename, source_dir / filename)
    shutil.copy2(wordmark_path(), source_dir / "iberian_ops.png")
    import esptool
    shutil.copytree(Path(esptool.__file__).parent, source_dir / "esptool",
                    ignore=shutil.ignore_patterns("__pycache__", "*.pyc"), dirs_exist_ok=True)
    licenses = OUTPUT / "licenses"
    licenses.mkdir(exist_ok=True)
    for name in ("esptool", "pyserial", "pyinstaller", "cryptography", "cffi", "ecdsa",
                 "reedsolo", "bitstring", "tibs", "intelhex", "PyYAML", "pycparser",
                 "esp-idf-nvs-partition-gen"):
        try:
            distribution = importlib.metadata.distribution(name)
        except importlib.metadata.PackageNotFoundError:
            continue
        for item in distribution.files or []:
            if any(word in str(item).lower() for word in ("license", "copying", "notice")):
                path = Path(distribution.locate_file(item))
                if path.is_file():
                    target = licenses / name / str(item).replace("/", "_").replace("\\", "_")
                    target.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(path, target)
    archive = ROOT / "dist" / ARCHIVE
    # List the intended files explicitly to avoid adding unrelated old outputs.
    package_files = [executable, OUTPUT / "LEEME.txt", OUTPUT / "firmware-manifest.json",
                     OUTPUT / "SHA256SUMS.txt"]
    package_files += [p for directory in (source_dir, licenses) for p in directory.rglob("*") if p.is_file()]
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as package:
        for path in package_files:
            package.write(path, path.relative_to(OUTPUT))
    print(f"\nPaquete: {archive}\nSHA256 del ejecutable: {checksum}")


if __name__ == "__main__":
    main()
