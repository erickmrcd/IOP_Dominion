"""Offline installer and LoRa field monitor for classic ESP32 game points."""

import hashlib
import contextlib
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


PROFILE = "field_dominion"
POINT_IDS = (1, 2, 3, 5, 6, 7, 8)  # ID 4 remains reserved for the organizer.
SEGMENTS = (
    ("0x1000", "bootloader.bin"),
    ("0x8000", "partitions.bin"),
    ("0xe000", "boot_app0.bin"),
    ("0x10000", "firmware.bin"),
)


def bundle_dir():
    return Path(getattr(sys, "_MEIPASS", Path(__file__).resolve().parent)) / "payload"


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


def generate_identity(directory, node_id, point_count):
    from esp_idf_nvs_partition_gen import nvs_partition_gen
    validate_identity(node_id, point_count)
    directory = directory.resolve()
    source = directory / "identity.csv"
    target = directory / "identity.bin"
    source.write_text(
        "key,type,encoding,value\niop-device,namespace,,\nschema,data,u8,1\n"
        f"node_id,data,u8,{node_id}\npoints,data,u8,{point_count}\n", encoding="utf-8"
    )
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


def all_links_recent(records, points, now):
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
            if (frame["mode"] != 2 or frame["nodes"] != points or frame["radio"] != 1 or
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


class Flasher:
    def __init__(self, root):
        import tkinter as tk
        from tkinter import ttk
        self.root = root
        self.events = queue.Queue()
        self.busy = False
        self.ports = {}
        self.transcript = ""
        self.monitors = {}
        self.records = {}
        self.provisioning = None
        root.title("IOP Dominion - Instalar nodos y probar LoRa")
        root.geometry("900x760")
        root.minsize(800, 700)
        panel = ttk.Frame(root, padding=16)
        panel.pack(fill="both", expand=True)
        ttk.Label(panel, text="Dominio - Nodos de campo", font=("Segoe UI", 17, "bold")).pack(anchor="w")
        ttk.Label(panel, text="Un firmware comun - IDs distintos - Tickets y LoRa 433 MHz").pack(anchor="w", pady=(0, 12))
        ttk.Label(panel, text=(
            "1. Para cargar, conecta un nodo por USB de datos, con antena LoRa puesta.\n"
            "2. Empieza con bateria/cargas desconectadas. Cada punto necesita un ID distinto.\n"
            "3. Elige numero de puntos, ID y COM. Instalar sustituye los ajustes anteriores.\n"
            "Si no conecta: manten BOOT, pulsa y suelta EN/RESET y suelta BOOT\n"
            "cuando empiece la escritura. Usa un ESP32 clasico de 4 MB, no C3/S3."
        ), justify="left").pack(anchor="w")
        config_row = ttk.Frame(panel)
        config_row.pack(fill="x", pady=(12, 0))
        ttk.Label(config_row, text="Puntos en partida:").pack(side="left", padx=(0, 8))
        self.count = ttk.Combobox(config_row, state="readonly", width=5, values=list(range(1, 8)))
        self.count.set("2")
        self.count.pack(side="left")
        ttk.Label(config_row, text="ID de este nodo:").pack(side="left", padx=(20, 8))
        self.node = ttk.Combobox(config_row, state="readonly", width=5, values=[1, 2])
        self.node.set("1")
        self.node.pack(side="left")
        ttk.Label(config_row, text="ID 4 reservado al organizador").pack(side="left", padx=12)
        self.count.bind("<<ComboboxSelected>>", self.update_nodes)
        row = ttk.Frame(panel)
        row.pack(fill="x", pady=12)
        ttk.Label(row, text="Puerto USB:").pack(side="left", padx=(0, 8))
        self.port = ttk.Combobox(row, state="readonly", width=48)
        self.port.pack(side="left", fill="x", expand=True)
        self.refresh = ttk.Button(row, text="Actualizar", command=self.refresh_ports)
        self.refresh.pack(side="left", padx=(8, 0))
        actions = ttk.Frame(panel)
        actions.pack(fill="x")
        self.install = ttk.Button(actions, text="Instalar Dominio en este nodo", command=self.start)
        self.install.pack(side="left")
        self.monitor = ttk.Button(actions, text="Monitorizar LoRa en este COM", command=self.start_monitor)
        self.monitor.pack(side="left", padx=8)
        ttk.Button(actions, text="Parar monitores", command=self.stop_monitors).pack(side="left")
        self.status = tk.StringVar(value="Preparado. No necesitas conexion remota ni Internet para cargar.")
        ttk.Label(panel, textvariable=self.status, wraplength=740).pack(anchor="w", pady=8)
        self.link_status = tk.StringVar(value="Enlace sin comprobar: para dos sentidos, monitoriza ambos COM o revisa ambas LCD.")
        ttk.Label(panel, textvariable=self.link_status, wraplength=850).pack(anchor="w", pady=(0, 8))
        self.progress = ttk.Progressbar(panel, mode="indeterminate")
        self.progress.pack(fill="x", pady=(0, 8))
        self.output = tk.Text(panel, height=12, wrap="word", state="disabled")
        self.output.pack(fill="both", expand=True)
        ttk.Button(panel, text="Guardar registro...", command=self.save_log).pack(anchor="e", pady=(8, 0))
        root.protocol("WM_DELETE_WINDOW", self.close)
        self.refresh_ports()
        root.after(100, self.drain_events)

    def update_nodes(self, _event=None):
        ids = POINT_IDS[:int(self.count.get())]
        self.node["values"] = ids
        if int(self.node.get()) not in ids:
            self.node.set(str(ids[0]))

    def refresh_ports(self):
        from serial.tools import list_ports
        previous = self.port.get()
        self.ports = {
            f"{item.device} - {item.description}": item.device
            for item in sorted(list_ports.comports(), key=lambda item: item.device)
        }
        self.port["values"] = list(self.ports)
        self.port.set(previous if previous in self.ports else (
            next(iter(self.ports)) if len(self.ports) == 1 else ""
        ))
        if not self.ports:
            self.status.set("No hay puertos. Revisa cable de datos y controlador USB; despues pulsa Actualizar.")

    def append(self, text):
        self.transcript = (self.transcript + text)[-200000:]
        self.output.configure(state="normal")
        self.output.insert("end", text.replace("\r", "\n"))
        if int(self.output.index("end-1c").split(".")[0]) > 1200:
            self.output.delete("1.0", "300.0")
        self.output.see("end")
        self.output.configure(state="disabled")

    def start(self):
        from tkinter import messagebox
        port = self.ports.get(self.port.get())
        if self.busy or not port:
            messagebox.showinfo("Selecciona el puerto", "Conecta un nodo y selecciona su puerto USB.")
            return
        if self.monitors:
            messagebox.showinfo("Monitores abiertos", "Pulsa Parar monitores antes de instalar.")
            return
        try:
            node_id, points = int(self.node.get()), int(self.count.get())
            validate_identity(node_id, points)
            validate_payload(bundle_dir())
        except Exception as error:
            messagebox.showerror("Paquete incorrecto", str(error))
            return
        if not messagebox.askokcancel("Preparar punto de Dominio", (
            f"Nodo ID {node_id}, partida de {points} puntos, puerto {port}.\n\n"
            "Se sustituyen la configuracion anterior, PIN y emparejamientos Bluetooth\n"
            "por una instalacion de prueba de campo.\n"
            "Usa el mismo numero de puntos y un ID distinto en cada unidad."
        )):
            return
        try:
            self.provisioning = tempfile.TemporaryDirectory(prefix="IOP-identidad-")
            identity = generate_identity(Path(self.provisioning.name), node_id, points)
            arguments = flash_arguments(bundle_dir(), port, identity)
        except Exception as error:
            if self.provisioning is not None:
                self.provisioning.cleanup()
                self.provisioning = None
            messagebox.showerror("No se pudo preparar la identidad", str(error))
            return
        self.busy = True
        self.install.configure(state="disabled")
        self.refresh.configure(state="disabled")
        self.port.configure(state="disabled")
        self.node.configure(state="disabled")
        self.count.configure(state="disabled")
        self.monitor.configure(state="disabled")
        self.status.set("Instalando. Puede tardar varios minutos. No desconectes el USB.")
        self.progress.start()
        self.records.clear()
        self.append(f"\n--- {PROFILE} / ID={node_id} / puntos={points} / {port} / 115200 baud ---\n")
        threading.Thread(target=self.worker, args=(arguments,), daemon=True).start()

    def worker(self, arguments):
        try:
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

    def drain_events(self):
        try:
            while True:
                kind, value = self.events.get_nowait()
                if kind == "text":
                    self.append(value)
                elif kind == "frame":
                    port, frame = value
                    self.records[(frame["node"], frame["peer"])] = {
                        "frame": frame, "time": time.monotonic(), "port": port,
                    }
                elif kind == "monitor_done":
                    self.monitors.pop(value, None)
                elif kind == "done":
                    self.busy = False
                    self.progress.stop()
                    self.install.configure(state="normal")
                    self.refresh.configure(state="normal")
                    self.port.configure(state="readonly")
                    self.node.configure(state="readonly")
                    self.count.configure(state="readonly")
                    self.monitor.configure(state="normal")
                    if self.provisioning is not None:
                        self.provisioning.cleanup()
                        self.provisioning = None
                    self.status.set(
                        "Carga verificada. Repite con otro ID en el segundo nodo y monitoriza LoRa."
                        if value else
                        "Carga fallida. Guarda el registro. Revisa BOOT/RESET, cable y puerto antes de repetir."
                    )
        except queue.Empty:
            pass
        now = time.monotonic()
        recent = [item for item in self.records.values() if now - item["time"] <= 6]
        lines = []
        for item in sorted(recent, key=lambda x: (x["frame"]["node"], x["frame"]["peer"])):
            f = item["frame"]
            lines.append(f"N{f['node']} <- N{f['peer']}: {f['health']}, RX={f['rx']}, "
                         f"RSSI={f.get('rssi', '?')} dBm, SNR={f.get('snr', '?')}, "
                         f"edad={f['age']} ms")
        heading = ("Recepcion en ambos sentidos observada recientemente."
                   if all_links_recent(self.records, int(self.count.get()), now)
                   else "Enlace completo pendiente: hacen falta datos recientes de todos los sentidos.")
        self.link_status.set(heading + ("\n" + "\n".join(lines[:6]) if lines else ""))
        self.root.after(100, self.drain_events)

    def start_monitor(self):
        from tkinter import messagebox
        port = self.ports.get(self.port.get())
        if self.busy or not port or port in self.monitors:
            return
        stop = threading.Event()
        self.monitors[port] = stop
        self.status.set("Monitor abierto. Puedes seleccionar otro COM y anadir el segundo nodo.")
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
        self.records.clear()
        if not self.busy:
            self.status.set("Cerrando monitores. Espera un momento antes de instalar.")

    def save_log(self):
        from tkinter import filedialog, messagebox
        path = filedialog.asksaveasfilename(defaultextension=".txt", initialfile="dominio-lora-registro.txt")
        if path:
            try:
                Path(path).write_text(self.transcript, encoding="utf-8")
            except OSError as error:
                messagebox.showerror("No se pudo guardar", str(error))

    def close(self):
        from tkinter import messagebox
        if self.busy:
            messagebox.showinfo("Carga en curso", "Espera a que termine antes de cerrar o desconectar.")
        else:
            self.stop_monitors()
            self.root.destroy()


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == "--esptool-log":
        return run_esptool(sys.argv[2], sys.argv[3:])
    if "--self-check" in sys.argv:
        import esptool
        from serial.tools import list_ports
        manifest = validate_payload(bundle_dir())
        with tempfile.TemporaryDirectory(prefix="IOP-self-check-") as temporary:
            for node_id in (1, 2):
                generate_identity(Path(temporary), node_id, 2)
        # Listing ports never opens a device or changes its reset lines.
        result = {"profile": manifest["profile"], "images": len(manifest["images"]),
                  "identity_checks": ["1/2", "2/2"], "point_ids": list(POINT_IDS),
                  "esptool": esptool.__version__, "ports": [p.device for p in list_ports.comports()]}
        encoded = json.dumps(result, indent=2)
        if "--report" in sys.argv:
            Path(sys.argv[sys.argv.index("--report") + 1]).write_text(encoded, encoding="utf-8")
        elif sys.stdout is not None:
            print(encoded)
        return 0
    import tkinter as tk
    from tkinter import messagebox
    root = tk.Tk()
    root.withdraw()
    try:
        validate_payload(bundle_dir())
    except Exception as error:
        messagebox.showerror("Firmware incompleto", str(error))
        root.destroy()
        return 1
    Flasher(root)
    root.deiconify()
    if "--smoke-gui" in sys.argv:
        root.after(700, root.destroy)
    root.mainloop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
