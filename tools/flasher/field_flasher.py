"""Offline installer and LoRa field monitor for classic ESP32 game points."""

import hashlib
import contextlib
import csv
import io
import json
import os
from pathlib import Path
import queue
import subprocess
import sys
import tempfile
import threading
import time
from types import SimpleNamespace

from desktop_updates import VERSION
from game_profiles import MODE_NAMES, POINT_IDS, firmware_settings, preset, relay_plan, validate_profile, validate_relay_plan


PROFILE = "field_dominion"
SEGMENTS = (
    ("0x1000", "bootloader.bin"),
    ("0x8000", "partitions.bin"),
    ("0xe000", "boot_app0.bin"),
    ("0x10000", "firmware.bin"),
)


def bundle_dir():
    if getattr(sys, "frozen", False):
        return Path(sys._MEIPASS) / "payload"
    return Path(__file__).resolve().parents[2] / ".pio" / "field-flasher" / "payload"


def validate_payload(directory):
    manifest = json.loads((directory / "manifest.json").read_text(encoding="utf-8"))
    if (manifest.get("profile"), manifest.get("chip"), manifest.get("identity")) != (
        PROFILE, "esp32", "nvs-v1"
    ):
        raise ValueError("El paquete no corresponde a Dominio de campo / ESP32 clasico.")
    if manifest.get("point_ids") != list(POINT_IDS):
        raise ValueError("Catalogo de identidades incompatible.")
    images = manifest.get("images", [])
    if [(item.get("offset"), item.get("file")) for item in images] != list(SEGMENTS):
        raise ValueError("La lista de imagenes del firmware no es valida.")
    for item in images:
        data = (directory / item["file"]).read_bytes()
        if not data or len(data) != item["size"]:
            raise ValueError("Tamano incorrecto: " + item["file"])
        if hashlib.sha256(data).hexdigest() != item["sha256"]:
            raise ValueError("El archivo esta danado: " + item["file"])
    return manifest


def validate_identity(node_id, point_count):
    if (type(node_id) is not int or type(point_count) is not int or
            not 1 <= point_count <= len(POINT_IDS) or node_id not in POINT_IDS[:point_count]):
        raise ValueError("Elige un ID de punto valido para el numero de nodos; ID 4 esta reservado.")


def generate_identity(directory, node_id, point_count, profile=None, relay=None):
    from esp_idf_nvs_partition_gen import nvs_partition_gen
    validate_identity(node_id, point_count)
    directory = directory.resolve()
    source = directory / "identity.csv"
    target = directory / "identity.bin"
    rows = [("key", "type", "encoding", "value"), ("iop-device", "namespace", "", ""),
            ("schema", "data", "u8", 1), ("node_id", "data", "u8", node_id),
            ("points", "data", "u8", point_count)]
    if profile is not None:
        validate_profile(profile)
        if profile["points"] != point_count:
            raise ValueError("El perfil y la identidad deben usar el mismo número de nodos.")
        settings = directory / "settings.json"
        settings.write_bytes(firmware_settings(profile))
        rows.extend([("iop-settings", "namespace", "", ""),
                     ("config", "file", "binary", settings)])
        if profile["mode"] == 6:
            validate_relay_plan(relay, profile)
            rows.extend([("iop-relay", "namespace", "", ""),
                         ("match_id", "data", "u32", relay["match_id"]),
                         ("interval_ms", "data", "u32", relay["interval_ms"]),
                         ("match_key", "data", "hex2bin", relay["match_key"])])
    with source.open("w", encoding="utf-8", newline="") as file:
        csv.writer(file).writerows(rows)
    arguments = SimpleNamespace(input=str(source), output=str(target), size="0x5000",
                                version=2, outdir=str(directory))
    with contextlib.redirect_stdout(io.StringIO()):
        nvs_partition_gen.generate(arguments)
    if target.stat().st_size != 0x5000:
        raise ValueError("La particion de identidad no tiene el tamano esperado.")
    return target


def flash_arguments(directory, port, identity):
    validate_payload(directory)
    if identity.stat().st_size != 0x5000:
        raise ValueError("Particion de identidad incompleta.")
    args = [
        "--chip", "esp32", "--port", port, "--baud", "115200",
        "--before", "default_reset", "--after", "hard_reset",
        "write_flash", "--flash_mode", "dio", "--flash_freq", "40m",
        "--flash_size", "4MB",
    ]
    for offset, filename in SEGMENTS:
        args.extend([offset, str(directory / filename)])
    args.extend(["0x9000", str(identity)])
    return args


def parse_field_line(line):
    if not line.startswith("[FIELD] {"):
        return None
    try:
        frame = json.loads(line[len("[FIELD] "):])
        for key in ("node", "peer", "nodes", "mode", "revision", "radio", "rx", "age", "seen"):
            if type(frame.get(key)) is not int or frame[key] < 0:
                return None
        validate_identity(frame["node"], frame["nodes"])
        validate_identity(frame["peer"], frame["nodes"])
        if frame["node"] == frame["peer"] or frame.get("health") not in ("ON", "ST", "OFF", "UNK"):
            return None
        return frame
    except (ValueError, KeyError, TypeError):
        return None


def all_links_recent(records, points, now, mode=2):
    ids = POINT_IDS[:points]
    if len(ids) < 2:
        return False
    revisions = set()
    for node in ids:
        for peer in ids:
            if node == peer:
                continue
            item = records.get((node, peer))
            if item is None or now - item["time"] > 6:
                return False
            frame = item["frame"]
            stale_ms = (max(1000, points * 500) + node * 53) * 3
            if (frame["mode"] != mode or frame["nodes"] != points or frame["radio"] != 1 or
                    frame["seen"] != 1 or frame["health"] != "ON" or frame["rx"] == 0 or
                    frame["age"] > stale_ms or frame["revision"] == 0):
                return False
            revisions.add(frame["revision"])
    return len(revisions) == 1


def child_command(logfile, arguments):
    prefix = [sys.executable]
    if not getattr(sys, "frozen", False):
        prefix.append(str(Path(__file__).resolve()))
    return prefix + ["--esptool-log", str(logfile)] + arguments


def run_esptool(logfile, arguments):
    # Windowed PyInstaller programs have no stdout. Use an explicit file for
    # the subprocess so esptool progress and failures are available offline.
    with open(logfile, "w", encoding="utf-8", buffering=1) as output:
        sys.stdout = output
        sys.stderr = output
        try:
            import esptool
            esptool.main(arguments)
            return 0
        except SystemExit as error:
            return error.code if isinstance(error.code, int) else 1
        except Exception:
            import traceback
            traceback.print_exc()
            return 1


class FieldService:
    def __init__(self):
        self.events = queue.Queue()
        self.monitors = {}

    @staticmethod
    def list_ports():
        from serial.tools import list_ports
        return {
            f"{item.device} · {item.description}": item.device
            for item in sorted(list_ports.comports(), key=lambda item: item.device)
        }

    def flash(self, port, node_id, profile, relay=None):
        threading.Thread(target=self.worker, args=(port, node_id, profile, relay), daemon=True).start()

    def worker(self, port, node_id, profile, relay):
        try:
            with tempfile.TemporaryDirectory(prefix="IOP-identidad-") as directory:
                identity = generate_identity(Path(directory), node_id, profile["points"], profile, relay)
                arguments = flash_arguments(bundle_dir(), port, identity)
                descriptor, path = tempfile.mkstemp(prefix="IOP-carga-", suffix=".log")
                os.close(descriptor)
                logfile = Path(path)
                self.events.put(("text", f"Registro de esta carga: {logfile}\n"))
                process = subprocess.Popen(
                    child_command(logfile, arguments),
                    creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
                )
                with logfile.open("r", encoding="utf-8", errors="replace") as output:
                    while True:
                        text = output.read()
                        if text:
                            self.events.put(("text", text))
                        if process.poll() is not None:
                            self.events.put(("text", output.read()))
                            break
                        time.sleep(0.1)
            self.events.put(("done", process.returncode == 0))
        except Exception as error:
            self.events.put(("text", f"\nError: {error}\n"))
            self.events.put(("done", False))

    def start_monitor(self, port):
        if port in self.monitors:
            return
        stop = threading.Event()
        self.monitors[port] = stop
        threading.Thread(target=self.monitor_worker, args=(port, stop), daemon=True).start()

    def monitor_worker(self, port, stop):
        import serial
        try:
            descriptor, path = tempfile.mkstemp(prefix=f"IOP-LoRa-{port}-", suffix=".log")
            os.close(descriptor)
            self.events.put(("text", f"\nMonitor {port}. Registro completo: {path}\n"))
            with serial.Serial(port=None, baudrate=115200, timeout=0.2) as connection:
                connection.dtr = False
                connection.rts = False
                connection.port = port
                connection.open()
                pending = bytearray()
                with open(path, "w", encoding="utf-8", buffering=1) as log:
                    while not stop.is_set():
                        data = connection.read(1024)
                        if not data:
                            continue
                        pending.extend(data)
                        while b"\n" in pending:
                            raw, _, rest = pending.partition(b"\n")
                            pending = bytearray(rest)
                            line = raw.decode("utf-8", errors="replace").strip()
                            tagged = f"[{port}] {line}\n"
                            log.write(tagged)
                            self.events.put(("text", tagged))
                            frame = parse_field_line(line)
                            if frame is not None:
                                self.events.put(("frame", (port, frame)))
                        if len(pending) > 8192:
                            pending.clear()
        except Exception as error:
            self.events.put(("text", f"\nMonitor {port}: {error}\n"))
        finally:
            self.events.put(("monitor_done", port))

    def stop_monitors(self):
        for stop in self.monitors.values():
            stop.set()



def main():
    if len(sys.argv) >= 3 and sys.argv[1] == "--esptool-log":
        return run_esptool(sys.argv[2], sys.argv[3:])
    if "--self-check" in sys.argv:
        import esptool
        from serial.tools import list_ports
        manifest = validate_payload(bundle_dir())
        with tempfile.TemporaryDirectory(prefix="IOP-self-check-") as temporary:
            directory = Path(temporary)
            for mode in MODE_NAMES:
                profile = preset(mode)
                relay = relay_plan(directory, profile, create=True) if mode == 6 else None
                generate_identity(directory, 1, profile["points"], profile, relay)
                if mode in (2, 6):
                    generate_identity(directory, 2, profile["points"], profile, relay)
        # Listing ports never opens a device or changes its reset lines.
        result = {"profile": manifest["profile"], "images": len(manifest["images"]),
                  "identity_checks": ["1/2", "2/2"], "point_ids": list(POINT_IDS),
                  "desktop_version": manifest.get("desktop_version", VERSION), "modes": list(MODE_NAMES),
                  "esptool": esptool.__version__, "ports": [p.device for p in list_ports.comports()]}
        encoded = json.dumps(result, indent=2)
        if "--report" in sys.argv:
            Path(sys.argv[sys.argv.index("--report") + 1]).write_text(encoded, encoding="utf-8")
        elif sys.stdout is not None:
            print(encoded)
        return 0
    import tkinter as tk
    from tkinter import messagebox
    from desktop_ui import Desktop
    root = tk.Tk()
    root.withdraw()
    try:
        manifest = validate_payload(bundle_dir())
    except Exception as error:
        messagebox.showerror("Firmware incompleto", str(error))
        root.destroy()
        return 1
    if "--smoke-gui" in sys.argv:
        with tempfile.TemporaryDirectory(prefix="IOP-gui-") as directory:
            app = Desktop(root, manifest, FieldService(), all_links_recent, home=Path(directory))
            root.deiconify()
            exercise_gui(app)
        return 0
    Desktop(root, manifest, FieldService(), all_links_recent)
    root.deiconify()
    root.mainloop()
    return 0


def exercise_gui(app):
    """Run the packaged navigation and editor, with a simulated USB port."""
    app.field.list_ports = lambda: {"COM3 · Bluetooth": "COM3", "COM9 · CP2102": "COM9"}
    app.scan_ports()
    app.change_step(1)
    assert app.primary.instate(["!disabled"])
    app.change_step(2)
    assert app.primary.instate(["!disabled"]) and app.review_target.get().endswith("COM9")
    app.field.list_ports = lambda: {"COM3 · Bluetooth": "COM3", "COM4 · Bluetooth": "COM4"}
    app.scan_ports()
    assert app.primary.instate(["disabled"]) and app.review_target.get().endswith("USB pendiente")
    app.show_page(1)
    from profile_editor import ProfileEditor
    editor = ProfileEditor(app.root, preset(5), True, lambda profile: app.store_profile(None, profile))
    editor.add_location({"name": "Patio", "coordinates": "0402", "password": "0123"})
    app.root.update()
    editor.submit()
    assert app.profile["rules"]["points"][-1]["coordinates"] == "0402"
    app.show_page(2)
    app.show_page(3)
    app.change_step(0)
    app.root.update()
    app.root.destroy()


if __name__ == "__main__":
    raise SystemExit(main())
