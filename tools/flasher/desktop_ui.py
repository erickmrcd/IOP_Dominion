"""Windows console for preparing, deploying and checking Dominion field nodes."""

import os
from pathlib import Path
import queue
import re
import subprocess
import threading
import time
import tkinter as tk
from tkinter import filedialog, messagebox, ttk
import uuid
import webbrowser

from desktop_updates import RELEASES_URL, VERSION, check_for_release, stage_release
from game_profiles import (MODE_DESCRIPTIONS, MODE_NAMES, POINT_IDS, data_home,
                           preset, read_profile, relay_plan, write_profile)
from profile_editor import ProfileEditor


BG = "#EFF2EF"
PAPER = "#FFFFFF"
INK = "#162C33"
MUTED = "#496168"
BORDER = "#CFDAD5"
NAV = "#102A32"
NAV_ACTIVE = "#21434A"
MINT = "#B1F5CA"
GREEN = "#1C604C"
FONT = "Segoe UI"
STEPS = ("Modalidad", "Conexión USB", "Instalación", "Comprobación")
PAGES = ("Instalación", "Modalidades", "Monitor LoRa", "Actualizaciones")


def style(root):
    root.configure(background=BG)
    root.option_add("*Font", (FONT, 10))
    theme = ttk.Style(root)
    theme.theme_use("clam")
    theme.configure(".", font=(FONT, 10), background=PAPER, foreground=INK)
    theme.configure("TButton", padding=(12, 8), borderwidth=1, relief="flat",
                    background="#E7EFEB", foreground=INK, bordercolor=BORDER)
    theme.map("TButton", background=[("pressed", BORDER), ("active", "#D7E7DF")],
              foreground=[("disabled", "#627A73")])
    theme.configure("Primary.TButton", background=GREEN, foreground=PAPER, bordercolor=GREEN,
                    font=(FONT, 10, "bold"))
    theme.map("Primary.TButton", background=[("disabled", "#E0EAE5"), ("active", "#124A3C")],
              foreground=[("disabled", "#627A73")])
    theme.configure("TCombobox", padding=6, fieldbackground=PAPER, arrowcolor=GREEN, bordercolor=BORDER)
    theme.map("TCombobox", fieldbackground=[("readonly", PAPER)], foreground=[("readonly", INK)],
              selectbackground=[("readonly", PAPER)], selectforeground=[("readonly", INK)])
    theme.configure("TEntry", padding=5, bordercolor=BORDER, fieldbackground=PAPER)
    theme.configure("Treeview", rowheight=31, fieldbackground=PAPER, borderwidth=0)
    theme.configure("Treeview.Heading", padding=(7, 6), font=(FONT, 9, "bold"),
                    background="#E7EFEB", borderwidth=0)
    theme.map("Treeview", background=[("selected", "#D9F3E4")], foreground=[("selected", INK)])
    theme.configure("Horizontal.TProgressbar", background=GREEN, troughcolor="#DDE9E1",
                    bordercolor="#DDE9E1", lightcolor=GREEN, darkcolor=GREEN)


def label(parent, text="", *, bg=PAPER, fg=INK, size=10, bold=False, **options):
    return tk.Label(parent, text=text, background=bg, foreground=fg,
                    font=(FONT, size, "bold" if bold else "normal"), justify="left", **options)


def card(parent, bg=PAPER, padding=23):
    return tk.Frame(parent, bg=bg, padx=padding, pady=padding,
                    highlightthickness=1, highlightbackground=BORDER if bg == PAPER else bg)


def button(parent, text, command, primary=False, **options):
    return ttk.Button(parent, text=text, command=command,
                      style="Primary.TButton" if primary else "TButton", **options)


class Desktop:
    def __init__(self, root, manifest, field, link_check, home=None):
        self.root, self.field, self.link_check = root, field, link_check
        self.version = manifest.get("desktop_version", VERSION)
        self.home = home if home is not None else data_home()
        self.profiles = {mode: preset(mode) for mode in MODE_NAMES}
        self.library_errors = 0
        self.read_library()
        self.profile_key = 2
        self.profile_option = tk.StringVar()
        self.usb = tk.StringVar()
        self.usb.trace_add("write", self.port_changed)
        self.explicit_usb = False
        self.node = tk.StringVar(value="1")
        self.records = {}
        self.ports = {}
        self.port_problem = ""
        self.transcript = ""
        self.completed = set()
        self.step = 0
        self.page = -1
        self.flash_state = "ready"
        self.flash_node = None
        self.relay_session = None
        self.flash_detail = tk.StringVar()
        self.review_target = tk.StringVar()
        self.release = None
        self.update_state = "idle"
        self.update_status = tk.StringVar(value="Consulta GitHub para buscar una versión más reciente.")
        self.download_percent = tk.IntVar()
        self.staged = None
        self.progress = None
        self.primary = None
        self.monitor_add = None
        self.monitor_summary = tk.StringVar()
        self.usb_summary = tk.StringVar()
        self.output = None
        self.link_table = None
        self.last_links = ()
        root.title("IOP Dominion · Consola de campo")
        root.geometry("1180x800")
        root.minsize(1000, 705)
        icon = Path(__file__).with_name("dominion.ico")
        if os.name == "nt" and icon.is_file():
            root.iconbitmap(str(icon))
        style(root)
        self.build_shell()
        self.show_page(0)
        self.scan_ports()
        root.after(100, self.drain_events)
        root.after(2000, self.poll_ports)
        root.protocol("WM_DELETE_WINDOW", self.close)

    @property
    def profile(self):
        return self.profiles[self.profile_key]

    def build_shell(self):
        rail = tk.Frame(self.root, width=220, background=NAV)
        rail.pack(side="left", fill="y")
        rail.pack_propagate(False)
        brand = tk.Frame(rail, background=NAV, padx=20, pady=28)
        brand.pack(fill="x")
        logo = tk.Canvas(brand, width=32, height=34, bg=NAV, highlightthickness=0)
        logo.pack(side="left")
        logo.create_rectangle(1, 5, 28, 29, fill=MINT, width=0)
        logo.create_rectangle(8, 11, 21, 14, fill=NAV, width=0)
        logo.create_rectangle(8, 18, 17, 21, fill=NAV, width=0)
        label(brand, "IOP DOMINION", bg=NAV, fg=PAPER, size=13, bold=True).pack(side="left", padx=(5, 0))
        group = tk.Frame(rail, bg=NAV, padx=13)
        group.pack(fill="x", pady=(5, 0))
        self.nav = []
        for index, name in enumerate(PAGES):
            item = tk.Button(group, text=name, command=lambda page=index: self.show_page(page), anchor="w",
                             relief="flat", borderwidth=0, cursor="hand2", padx=13, pady=11,
                             takefocus=True, activebackground=NAV_ACTIVE, activeforeground=PAPER,
                             highlightthickness=1, highlightbackground=NAV, highlightcolor=MINT)
            item.pack(fill="x", pady=2)
            self.nav.append(item)
        footer = tk.Frame(rail, bg=NAV, padx=23, pady=22)
        footer.pack(side="bottom", fill="x")
        label(footer, "ESP32 DevKit", bg=NAV, fg=PAPER, bold=True).pack(anchor="w")
        label(footer, f"USB  /  LoRa 433 MHz\nWindows · {self.version}", bg=NAV,
              fg="#B3CBCB", size=9).pack(anchor="w", pady=(4, 0))
        workspace = tk.Frame(self.root, bg=BG, padx=30, pady=22)
        workspace.pack(side="left", fill="both", expand=True)
        header = tk.Frame(workspace, bg=BG)
        header.pack(fill="x")
        label(header, "Consola de campo", bg=BG, fg=MUTED, bold=True).pack(side="left")
        label(header, bg=BG, fg=GREEN, bold=True, textvariable=self.usb_summary).pack(side="right")
        self.content = tk.Frame(workspace, bg=BG)
        self.content.pack(fill="both", expand=True, pady=(16, 0))

    def show_page(self, page):
        if self.progress is not None:
            self.progress.stop()
        self.progress = self.primary = self.output = self.link_table = self.monitor_add = None
        self.last_links = ()
        for child in self.content.winfo_children():
            child.destroy()
        self.page = page
        for index, item in enumerate(self.nav):
            active = index == page
            item.configure(bg=NAV_ACTIVE if active else NAV, fg=MINT if active else "#D5E4E3",
                           font=(FONT, 11, "bold" if active else "normal"))
        (self.install_page, self.library_page, self.monitor_page, self.updates_page)[page]()

    def heading(self, title, description):
        label(self.content, title, bg=BG, size=26, bold=True).pack(anchor="w")
        label(self.content, description, bg=BG, fg=MUTED, size=11,
              wraplength=670).pack(anchor="w", pady=(4, 17))

    def change_step(self, step):
        self.step = step
        self.show_page(0)

    def install_page(self):
        self.heading("Preparar un nodo", "Elige la modalidad de la partida y carga cada ESP32 con su propio ID.")
        steps = tk.Frame(self.content, bg=BG)
        steps.pack(fill="x", pady=(0, 14))
        for index, name in enumerate(STEPS):
            current = index == self.step
            text = f"{'✓' if index < self.step else index + 1}   {name}"
            label(steps, text, bg=GREEN if current else "#DCE7E1", fg=PAPER if current else INK,
                  bold=current, padx=6, pady=9).pack(side="left", fill="x", expand=True, padx=(0, 4))

        columns = tk.Frame(self.content, bg=BG)
        columns.pack(fill="both", expand=True)
        work = card(columns)
        diagram = card(columns, bg=NAV, padding=18)
        work.pack(side="left", fill="both", expand=True, padx=(0, 14))
        diagram.pack(side="right", fill="y")
        (self.choose_profile, self.choose_port, self.review_install, self.verify_install)[self.step](work)
        self.draw_plan(diagram)

    def section(self, parent, title, description, wrap=430):
        label(parent, title, size=17, bold=True).pack(anchor="w")
        label(parent, description, fg=MUTED, wraplength=wrap).pack(anchor="w", pady=(6, 18))

    def wizard_footer(self, parent, title, action):
        footer = tk.Frame(parent, bg=PAPER)
        footer.pack(side="bottom", fill="x", pady=(12, 0))
        if self.step and self.flash_state != "writing":
            button(footer, "Anterior", lambda: self.change_step(self.step - 1)).pack(side="left")
        self.primary = button(footer, title, action, primary=True)
        self.primary.pack(side="right")
        return footer

    def choose_profile(self, parent):
        self.section(parent, "Modalidad de partida", "Selecciona un perfil existente o crea una variante con tus propias reglas.")
        label(parent, "Perfil de juego", bold=True).pack(anchor="w")
        choices = self.profile_choices()
        self.profile_option.set(next(title for title, key in choices.items() if key == self.profile_key))
        selector = ttk.Combobox(parent, state="readonly", values=list(choices), textvariable=self.profile_option)
        selector.pack(fill="x", pady=(5, 10))
        selector.bind("<<ComboboxSelected>>", lambda _: self.select_profile(choices[selector.get()]))
        label(parent, MODE_DESCRIPTIONS[self.profile["mode"]], fg=MUTED, wraplength=370).pack(anchor="w")
        button(parent, "Gestionar modalidades", lambda: self.show_page(1)).pack(anchor="w", pady=(14, 0))
        if self.profile["mode"] == 6:
            button(parent, "Generar otra partida de relevo", self.new_relay_session).pack(anchor="w", pady=(8, 0))
        self.wizard_footer(parent, "Continuar", lambda: self.change_step(1))

    def choose_port(self, parent):
        self.section(parent, "Conecta el ESP32",
                     "Conecta la antena LoRa y usa un cable USB de datos. Para la instalación inicial, "
                     "deja la batería y las cargas desconectadas.")
        label(parent, "Puerto USB", bold=True).pack(anchor="w")
        self.port_picker(parent).pack(fill="x", pady=(5, 9))
        label(parent, textvariable=self.port_help, fg=MUTED, wraplength=420).pack(anchor="w")
        node_row = tk.Frame(parent, bg=PAPER)
        node_row.pack(anchor="w", pady=(18, 0))
        label(node_row, "ID de este nodo", bold=True).pack(side="left", padx=(0, 12))
        identity = ttk.Combobox(node_row, state="readonly", width=5, textvariable=self.node,
                                values=POINT_IDS[:self.profile["points"]])
        identity.pack(side="left")
        label(parent, "Usa un ID distinto para cada unidad.", fg=MUTED).pack(anchor="w", pady=(8, 0))
        self.wizard_footer(parent, "Revisar instalación", lambda: self.change_step(2))
        self.port_changed()

    def review_install(self, parent):
        if self.flash_state == "writing":
            self.section(parent, "Instalando el firmware",
                         "Mantén el USB conectado hasta que termine la verificación de escritura.")
            label(parent, textvariable=self.flash_detail, fg=MUTED, wraplength=420).pack(anchor="w")
            self.progress = ttk.Progressbar(parent, mode="indeterminate")
            self.progress.pack(fill="x", pady=16)
            self.progress.start(12)
            return
        failed = self.flash_state == "failed"
        label(parent, "La carga no pudo completarse" if failed else "Revisa antes de instalar",
              size=17, bold=True).pack(anchor="w")
        label(parent, textvariable=self.review_target, wraplength=410,
              fg=MUTED).pack(anchor="w", pady=(6, 18))
        if failed:
            label(parent, "Comprueba el cable y cierra las aplicaciones que ocupen el COM. "
                  "Si se queda en «Connecting», mantén BOOT, pulsa EN/RESET y suelta BOOT al empezar la escritura.",
                  fg=MUTED, wraplength=420).pack(anchor="w")
            button(parent, "Ver registro de carga", lambda: self.show_page(2)).pack(anchor="w", pady=(10, 0))
        else:
            warning = tk.Frame(parent, bg="#FCF2D9", padx=13, pady=12)
            warning.pack(fill="x")
            label(warning, "La instalación restablece los ajustes del nodo", bg="#FCF2D9", bold=True,
                  wraplength=400).pack(anchor="w")
            label(warning, "Se sustituyen la configuración, el PIN de servicio y los emparejamientos Bluetooth.",
                  bg="#FCF2D9", fg="#5C5134", wraplength=400).pack(anchor="w", pady=(4, 0))
        self.wizard_footer(parent, "Reintentar" if failed else "Instalar en este nodo", self.start_flash)
        self.port_changed()

    def verify_install(self, parent):
        count = self.profile["points"]
        remaining = [node for node in POINT_IDS[:count] if node not in self.completed]
        self.section(parent, f"Nodo {self.flash_node} · escritura verificada",
                     "Confirma en el maletín que aparece el ID esperado y comprueba la pantalla, "
                     "el teclado y los dos pulsadores.")
        if remaining:
            explanation = f"Quedan {len(remaining)} de {count} nodos. Conecta el siguiente y repite la instalación."
            action = ("Preparar nodo siguiente", lambda: self.next_node(remaining[0]))
        elif self.profile["mode"] == 5:
            explanation = "Selecciona un bando e inicia una descarga de prueba con las coordenadas y la clave del perfil."
            action = ("Volver a modalidades", lambda: self.show_page(1))
        elif self.profile["mode"] == 6:
            explanation = "Comprueba los IDs 1 y 2 y los contadores iniciales de ambos equipos en cada pantalla."
            action = ("Volver a modalidades", lambda: self.show_page(1))
        elif count > 1:
            explanation = "Enciende los nodos y verifica la recepción LoRa en ambos sentidos con el monitor o en sus LCD."
            action = ("Abrir monitor LoRa", lambda: self.show_page(2))
        else:
            explanation = "Captura y neutraliza el punto desde sus mandos para comprobar la modalidad."
            action = ("Volver a modalidades", lambda: self.show_page(1))
        label(parent, explanation, fg=MUTED, wraplength=430).pack(anchor="w")
        self.wizard_footer(parent, *action)

    def draw_plan(self, parent):
        count = self.profile["points"]
        mode = self.profile["mode"]
        label(parent, "Plan de despliegue", bg=NAV, fg=PAPER, size=13, bold=True).pack(anchor="w")
        label(parent, self.profile["name"], bg=NAV, fg="#B3CBCB", wraplength=205).pack(anchor="w", pady=(4, 0))
        canvas = tk.Canvas(parent, width=210, height=155, bg=NAV, highlightthickness=0)
        canvas.pack(pady=(12, 8))
        sites = ((104, 78), (104, 25), (167, 47), (167, 109), (104, 131), (41, 109), (41, 47))
        if count == 2:
            sites = ((51, 78), (156, 78))
        if mode not in (5, 6):
            origins = sites if mode == 4 else (sites[0],) * count
            for origin, target in zip(origins, sites[1:count]):
                canvas.create_line(*origin, *target, fill="#628784", dash=(3, 5), width=2)
        for node, (x, y) in zip(POINT_IDS[:count], sites):
            verified = node in self.completed
            canvas.create_oval(x-18, y-18, x+18, y+18, outline=MINT if verified else "#7FA4A1",
                               fill=MINT if verified else NAV_ACTIVE, width=2)
            canvas.create_text(x, y, text=str(node), fill=NAV if verified else PAPER, font=(FONT, 11, "bold"))
        label(parent, f"{len(self.completed)} de {count} cargas verificadas", bg=NAV, fg=MINT,
              bold=True, wraplength=205).pack(anchor="w")
        hints = {
            3: f"Colina: nodo {POINT_IDS[0]}.",
            4: "Orden de sectores: " + " → ".join(map(str, POINT_IDS[:count])),
            5: "Descarga local en cada equipo.",
            6: (f"Partida compartida {self.relay_session['match_id']}." if self.relay_session
                else "Los dos maletines recibirán la misma partida."),
        }
        hint = hints.get(mode, "ID 4 reservado al organizador." if count > 3
                         else "Los enlaces se comprueban en el monitor LoRa.")
        label(parent, hint, bg=NAV, fg="#B3CBCB", wraplength=205).pack(anchor="w", pady=(8, 0))

    def profile_choices(self):
        return {f"{value['name']}  ·  {'Plantilla' if isinstance(key, int) else 'Personalizado'}": key
                for key, value in self.profiles.items()}

    def select_profile(self, key):
        if key != self.profile_key:
            self.profile_key = key
            self.completed.clear()
            self.relay_session = None
            self.node.set("1")
            self.flash_state = "ready"
            self.step = 0
        if self.page == 0:
            self.show_page(0)

    def next_node(self, node):
        self.node.set(str(node))
        self.flash_state = "ready"
        self.change_step(1)

    def port_picker(self, parent):
        row = tk.Frame(parent, bg=PAPER)
        self.port_combo = ttk.Combobox(row, state="readonly", width=22, textvariable=self.usb,
                                       values=list(self.ports))
        self.port_combo.bind("<<ComboboxSelected>>", self.confirm_usb_selection)
        self.port_combo.pack(side="left", fill="x", expand=True)
        button(row, "Buscar puertos", self.scan_ports).pack(side="left", padx=(8, 0))
        self.port_help = tk.StringVar()
        return row

    def confirm_usb_selection(self, _):
        self.explicit_usb = True

    def poll_ports(self):
        self.scan_ports()
        self.root.after(2000, self.poll_ports)

    def scan_ports(self):
        if self.flash_state == "writing":
            return
        try:
            self.ports = self.field.list_ports()
            self.port_problem = ""
        except OSError as error:
            self.ports = {}
            self.port_problem = f"Windows no pudo enumerar los puertos: {error}"
        if hasattr(self, "port_combo") and self.port_combo.winfo_exists():
            self.port_combo.configure(values=list(self.ports))
        if self.usb.get() not in self.ports:
            self.explicit_usb = False
        if not self.explicit_usb:
            preferred = [name for name in self.ports if "CP210" in name.upper()]
            choices = preferred or list(self.ports)
            selection = choices[0] if len(choices) == 1 else ""
            if selection != self.usb.get():
                self.usb.set(selection)
        count = len(self.ports)
        self.usb_summary.set(f"USB  /  {count} {'puerto' if count == 1 else 'puertos'}")
        self.port_changed()

    def port_changed(self, *_):
        if not hasattr(self, "ports"):
            return
        port = self.ports.get(self.usb.get())
        if hasattr(self, "port_help"):
            self.port_help.set(self.port_problem or (
                "Puerto seleccionado. Confirma el ID antes de continuar." if port else
                "Selecciona el COM del nodo." if self.ports else
                "Esperando USB. Si no aparece un COM, revisa el cable y el controlador CP2102."))
        if self.step == 2:
            self.review_target.set(f"{self.profile['name']} · Nodo {self.node.get()} de {self.profile['points']} · "
                                   f"{port or 'USB pendiente'}")
        if self.page == 0 and self.step in (1, 2) and self.primary is not None:
            self.primary.configure(state="normal" if port else "disabled")
        if self.monitor_add is not None:
            available = port and port not in self.field.monitors and self.flash_state != "writing"
            self.monitor_add.configure(state="normal" if available else "disabled")

    def start_flash(self):
        port = self.ports.get(self.usb.get())
        if not port or self.flash_state == "writing":
            return
        if self.field.monitors:
            messagebox.showinfo("Puerto en uso", "Detén las sesiones del monitor LoRa antes de instalar.",
                                parent=self.root)
            return
        node = int(self.node.get())
        if not messagebox.askokcancel("Confirmar instalación",
                                      f"Se restablecerán los ajustes del nodo {node} en {port}. "
                                      "¿Quieres cargar el perfil seleccionado?", parent=self.root):
            return
        if self.profile["mode"] == 6 and self.relay_session is None:
            try:
                self.relay_session = relay_plan(self.home, self.profile, create=True)
            except (OSError, ValueError) as error:
                messagebox.showerror("No se pudo preparar la partida", str(error), parent=self.root)
                return
        self.flash_node = node
        self.flash_state = "writing"
        self.completed.discard(node)
        self.records.clear()
        self.flash_detail.set("Preparando la imagen y la configuración del nodo…")
        self.append(f"\n--- {self.profile['name']} / Nodo {node} / {port} ---\n")
        self.field.flash(port, node, self.profile, self.relay_session)
        self.show_page(0)

    def new_relay_session(self):
        if not messagebox.askokcancel("Nueva partida de relevo",
                                      "Genera una partida nueva y carga el mismo perfil en ambos maletines.",
                                      parent=self.root):
            return
        try:
            self.relay_session = relay_plan(self.home, self.profile, create=True, replace=True)
        except (OSError, ValueError) as error:
            messagebox.showerror("No se pudo preparar la partida", str(error), parent=self.root)
            return
        self.completed.clear()
        self.node.set("1")
        self.change_step(0)

    def read_library(self):
        try:
            for path in sorted((self.home / "perfiles").glob("*.json")):
                try:
                    profile = read_profile(path)
                    if any(isinstance(key, Path) and value["name"].casefold() == profile["name"].casefold()
                           for key, value in self.profiles.items()):
                        raise ValueError("Nombre duplicado")
                    self.profiles[path] = profile
                except (OSError, ValueError):
                    self.library_errors += 1
        except OSError:
            self.library_errors += 1

    def library_page(self):
        self.heading("Modalidades de juego", "Guarda variantes reutilizables con tus reglas, tiempos y ubicaciones.")
        panel = card(self.content)
        panel.pack(fill="both", expand=True)
        tools = tk.Frame(panel, bg=PAPER)
        tools.pack(fill="x", pady=(0, 13))
        busy = self.flash_state == "writing"
        button(tools, "Nuevo perfil", lambda: self.open_editor(2), primary=True,
               state="disabled" if busy else "normal").pack(side="left")
        button(tools, "Importar perfil", self.import_profile,
               state="disabled" if busy else "normal").pack(side="left", padx=8)
        if self.library_errors:
            label(panel, f"Perfiles sin cargar: {self.library_errors}. Revisa la carpeta de perfiles.",
                  fg=MUTED, wraplength=570).pack(anchor="w", pady=(0, 7))
        keys = list(self.profiles)
        rows = tk.Frame(panel, bg=PAPER)
        rows.pack(fill="both", expand=True)
        table = ttk.Treeview(rows, columns=("profile", "mode", "nodes"), show="headings", selectmode="browse",
                             height=5)
        scroll = ttk.Scrollbar(rows, command=table.yview)
        table.configure(yscrollcommand=scroll.set)
        table.pack(side="left", fill="both", expand=True)
        scroll.pack(side="right", fill="y")
        for col, heading, width in (("profile", "Perfil", 275), ("mode", "Plantilla", 162), ("nodes", "Nodos", 55)):
            table.heading(col, text=heading, anchor="w")
            table.column(col, width=width, stretch=col != "nodes", anchor="w")
        for index, key in enumerate(keys):
            profile = self.profiles[key]
            name = profile["name"] + ("  ·  Plantilla" if isinstance(key, int) else "")
            table.insert("", "end", iid=str(index), values=(name, MODE_NAMES[profile["mode"]], profile["points"]))
        table.selection_set(str(keys.index(self.profile_key)))
        table.see(str(keys.index(self.profile_key)))
        detail = tk.StringVar()
        label(panel, textvariable=detail, fg=MUTED, wraplength=650).pack(anchor="w", pady=12)
        actions = tk.Frame(panel, bg=PAPER)
        actions.pack(fill="x")

        def selected():
            return keys[int(table.selection()[0])]

        def prepare():
            self.select_profile(selected())
            self.change_step(0)

        def select_details(_=None):
            if not table.selection():
                return
            key = selected()
            profile = self.profiles[key]
            detail.set(MODE_DESCRIPTIONS[profile["mode"]])
            edit.configure(text="Crear variante" if isinstance(key, int) else "Editar perfil")
            remove.configure(state="disabled" if isinstance(key, int) or busy else "normal")

        button(actions, "Usar para instalar", prepare, primary=True,
               state="disabled" if busy else "normal").pack(side="left")
        edit = button(actions, "Editar perfil", lambda: self.open_editor(selected()),
                      state="disabled" if busy else "normal")
        edit.pack(side="left", padx=8)
        button(actions, "Exportar", lambda: self.export_profile(selected())).pack(side="left")
        remove = button(actions, "Eliminar", lambda: self.remove_profile(selected()))
        remove.pack(side="right")
        table.bind("<<TreeviewSelect>>", select_details)
        select_details()

    def open_editor(self, key):
        profile = self.profiles[key]
        source = key if isinstance(key, Path) else None
        ProfileEditor(self.root, profile, source is None,
                      lambda value: self.store_profile(source, value))

    def store_profile(self, key, profile):
        if any(isinstance(other, Path) and other != key and value["name"].casefold() == profile["name"].casefold()
               for other, value in self.profiles.items()):
            raise ValueError("Ya existe un perfil personalizado con ese nombre.")
        target = key or (self.home / "perfiles" / f"{uuid.uuid4().hex}.json")
        write_profile(target, profile)
        self.profiles[target] = profile
        if self.profile_key == target:
            self.completed.clear()
            self.relay_session = None
            self.flash_state = "ready"
            self.node.set("1")
            self.step = 0
        else:
            self.select_profile(target)
        self.show_page(1)

    def import_profile(self):
        path = filedialog.askopenfilename(parent=self.root, filetypes=[("Perfil de Dominion", "*.json")])
        if path:
            try:
                self.store_profile(None, read_profile(Path(path)))
            except (OSError, ValueError) as error:
                messagebox.showerror("No se pudo importar el perfil", str(error), parent=self.root)

    def export_profile(self, key):
        if self.profiles[key]["mode"] == 5 and not messagebox.askokcancel(
            "Exportar misión", "El archivo contiene las claves de las ubicaciones. Compártelo con la organización.",
            parent=self.root
        ):
            return
        path = filedialog.asksaveasfilename(parent=self.root, defaultextension=".json",
                                            initialfile="perfil-dominion.json",
                                            filetypes=[("Perfil de Dominion", "*.json")])
        if path:
            try:
                write_profile(Path(path), self.profiles[key])
            except (OSError, ValueError) as error:
                messagebox.showerror("No se pudo exportar el perfil", str(error), parent=self.root)

    def remove_profile(self, key):
        if not messagebox.askyesno("Eliminar perfil", f"¿Eliminar «{self.profiles[key]['name']}» de tu biblioteca?",
                                   parent=self.root):
            return
        try:
            key.unlink(missing_ok=True)
        except OSError as error:
            messagebox.showerror("No se pudo eliminar el perfil", str(error), parent=self.root)
            return
        del self.profiles[key]
        if key == self.profile_key:
            self.select_profile(2)
        self.show_page(1)

    def monitor_page(self):
        self.heading("Monitor LoRa", "Abre el puerto de cada nodo para comprobar qué equipos se reciben entre sí.")
        panel = card(self.content, padding=16)
        panel.pack(fill="x", pady=(0, 12))
        controls = tk.Frame(panel, bg=PAPER)
        controls.pack(fill="x")
        self.port_picker(controls).pack(side="left", fill="x", expand=True, padx=(0, 10))
        self.monitor_add = button(controls, "Abrir puerto", self.start_monitor, primary=True)
        self.monitor_add.pack(side="left", padx=(0, 8))
        button(controls, "Detener monitores", self.stop_monitors).pack(side="left")
        label(panel, textvariable=self.monitor_summary, fg=GREEN, bold=True,
              wraplength=660).pack(anchor="w", pady=(10, 6))
        links = tk.Frame(panel, bg=PAPER)
        links.pack(fill="x")
        columns = (("source", "Nodo", 60), ("peer", "Recibe de", 78), ("health", "Estado", 68),
                   ("rx", "RX", 48), ("rssi", "RSSI", 80), ("snr", "SNR", 76), ("age", "Edad", 76))
        self.link_table = ttk.Treeview(links, columns=[item[0] for item in columns], show="headings", height=3)
        scroll = ttk.Scrollbar(links, command=self.link_table.yview)
        self.link_table.configure(yscrollcommand=scroll.set)
        for key, name, width in columns:
            self.link_table.heading(key, text=name, anchor="w")
            self.link_table.column(key, width=width, anchor="w")
        self.link_table.pack(side="left", fill="x", expand=True)
        scroll.pack(side="right", fill="y")
        console = card(self.content, bg=NAV, padding=12)
        console.pack(fill="both", expand=True)
        header = tk.Frame(console, bg=NAV)
        header.pack(fill="x", pady=(0, 8))
        label(header, "Registro técnico", bg=NAV, fg=PAPER, bold=True).pack(side="left")
        button(header, "Guardar registro", self.save_log).pack(side="right")
        log = tk.Frame(console, bg=NAV)
        log.pack(fill="both", expand=True)
        self.output = tk.Text(log, bg="#0B2028", fg="#D0E6DF", font=("Consolas", 9),
                              relief="flat", height=4, wrap="word", padx=8, pady=8,
                              highlightthickness=0)
        scroll_log = ttk.Scrollbar(log, command=self.output.yview)
        self.output.configure(yscrollcommand=scroll_log.set)
        self.output.pack(side="left", fill="both", expand=True)
        scroll_log.pack(side="right", fill="y")
        self.output.insert("1.0", self.transcript)
        self.output.see("end")
        self.output.configure(state="disabled")
        self.port_changed()
        self.render_links()

    def start_monitor(self):
        port = self.ports.get(self.usb.get())
        if port and self.flash_state != "writing":
            self.field.start_monitor(port)
            self.port_changed()
            self.render_links()

    def stop_monitors(self):
        self.field.stop_monitors()
        self.records.clear()
        self.render_links()

    def render_links(self):
        if self.link_table is None:
            return
        now = time.monotonic()
        profile = self.profile
        fresh = {key: item for key, item in self.records.items() if now - item["time"] <= 6}
        full = self.link_check(fresh, profile["points"], now, profile["mode"])
        count = len(self.field.monitors)
        if profile["mode"] == 6:
            status = "Los jugadores intercambian los relevos entre los dos maletines."
        elif full:
            status = "Recepción reciente en todos los sentidos esperados."
        elif profile["points"] == 1:
            status = "El perfil seleccionado tiene un único nodo."
        elif count:
            status = f"{count} sesiones · Esperando recepción reciente y configuración coincidente."
        else:
            status = "Abre los puertos de los nodos para medir la recepción."
        self.monitor_summary.set(f"{profile['name']} · {status}")
        rows = tuple((f"N{node}", f"N{peer}", item["frame"]["health"], item["frame"]["rx"],
                      item["frame"].get("rssi", "—"), item["frame"].get("snr", "—"),
                      f"{item['frame']['age']} ms") for (node, peer), item in sorted(fresh.items()))
        if rows != self.last_links:
            children = self.link_table.get_children()
            if children:
                self.link_table.delete(*children)
            for values in rows:
                self.link_table.insert("", "end", values=values)
            self.last_links = rows

    def append(self, text):
        text = text.replace("\r\n", "\n").replace("\r", "\n")
        self.transcript = (self.transcript + text)[-200000:]
        if self.output is not None:
            self.output.configure(state="normal")
            self.output.insert("end", text)
            if int(self.output.index("end-1c").split(".")[0]) > 1200:
                self.output.delete("1.0", "300.0")
            self.output.see("end")
            self.output.configure(state="disabled")
        if self.flash_state == "writing":
            updates = re.findall(r"(?:Writing at [^\n]+|Connecting\.{2,}|Hash of data verified\.?)", text)
            if updates:
                last = updates[-1]
                if last.startswith("Connecting"):
                    detail = "Conectando con el cargador de arranque…"
                elif last.startswith("Hash"):
                    detail = "Verificando el contenido escrito…"
                else:
                    detail = last.replace("Writing at", "Escribiendo en", 1)
                self.flash_detail.set(detail)

    def save_log(self):
        path = filedialog.asksaveasfilename(parent=self.root, defaultextension=".txt",
                                            initialfile="dominion-registro.txt")
        if path:
            try:
                Path(path).write_text(self.transcript, encoding="utf-8")
            except OSError as error:
                messagebox.showerror("No se pudo guardar el registro", str(error), parent=self.root)

    def updates_page(self):
        self.heading("Actualizaciones", "Busca versiones del ejecutable Windows y abre una copia nueva desde la aplicación.")
        panel = card(self.content)
        panel.pack(fill="both", expand=True)
        self.section(panel, f"Versión actual · {self.version}",
                     "Canal estable de IOP Dominion en GitHub Releases.", wrap=590)
        actions = tk.Frame(panel, bg=PAPER)
        actions.pack(fill="x", pady=(0, 10))
        working = self.update_state in ("checking", "downloading")
        button(actions, "Buscar actualizaciones", self.check_updates, primary=self.release is None,
               state="disabled" if working else "normal").pack(side="left")
        button(actions, "Ver publicación", lambda: webbrowser.open(
            self.release.page if self.release else RELEASES_URL)).pack(side="left", padx=8)
        label(panel, textvariable=self.update_status, fg=MUTED, wraplength=640).pack(anchor="w", pady=(4, 10))
        if self.release is not None:
            label(panel, f"Disponible · {self.release.version}", size=14, bold=True).pack(anchor="w", pady=(5, 7))
            if self.update_state == "downloading":
                ttk.Progressbar(panel, variable=self.download_percent, maximum=100).pack(fill="x", pady=(0, 8))
            notes = tk.Text(panel, height=7, wrap="word", relief="flat", background="#F0F5F1",
                            foreground=INK, padx=10, pady=7, font=(FONT, 10))
            notes.insert("1.0", self.release.notes or "Consulta la publicación para ver los cambios.")
            notes.configure(state="disabled")
            notes.pack(fill="both", expand=True, pady=(0, 10))
            button(panel, "Abrir versión descargada" if self.staged else "Descargar y abrir",
                   self.open_update if self.staged else self.download_update, primary=True,
                   state="disabled" if working else "normal").pack(anchor="w")

    def check_updates(self):
        self.release = self.staged = None
        self.update_state = "checking"
        self.update_status.set("Consultando GitHub…")
        self.show_page(3)

        def worker():
            try:
                self.field.events.put(("release", check_for_release(self.version)))
            except (OSError, ValueError) as error:
                self.field.events.put(("update_error", str(error)))
        threading.Thread(target=worker, daemon=True).start()

    def download_update(self):
        if self.flash_state == "writing" or self.field.monitors:
            messagebox.showinfo("Sesiones abiertas", "Termina la carga y detén los monitores antes de actualizar.",
                                parent=self.root)
            return
        release = self.release
        self.update_state = "downloading"
        self.download_percent.set(0)
        self.update_status.set("Descargando y verificando el paquete publicado por GitHub…")
        self.show_page(3)

        def worker():
            try:
                path = stage_release(release, self.home / "versiones",
                                     lambda percent: self.field.events.put(("download", percent)))
                self.field.events.put(("staged", path))
            except Exception as error:
                self.field.events.put(("update_error", str(error)))
        threading.Thread(target=worker, daemon=True).start()

    def open_update(self):
        if self.flash_state == "writing" or self.field.monitors:
            self.update_status.set("Termina la carga y detén los monitores antes de abrir la nueva versión.")
            return
        try:
            subprocess.Popen([str(self.staged)], cwd=self.staged.parent,
                             env=os.environ | {"PYINSTALLER_RESET_ENVIRONMENT": "1"})
        except OSError as error:
            self.update_status.set(f"No se pudo abrir la versión descargada: {error}")
            return
        self.root.destroy()

    def drain_events(self):
        for _ in range(400):
            try:
                kind, value = self.field.events.get_nowait()
            except queue.Empty:
                break
            if kind == "text":
                self.append(value)
            elif kind == "frame":
                port, frame = value
                stop = self.field.monitors.get(port)
                if stop is not None and not stop.is_set():
                    self.records[(frame["node"], frame["peer"])] = {
                        "frame": frame, "time": time.monotonic(), "port": port}
            elif kind == "monitor_done":
                self.field.monitors.pop(value, None)
                self.port_changed()
            elif kind == "done":
                self.flash_state = "ready" if value else "failed"
                self.usb_summary.set("USB  /  carga verificada" if value else "USB  /  carga interrumpida")
                if value:
                    self.completed.add(self.flash_node)
                    self.step = 3
                self.show_page(self.page)
            elif kind == "download":
                self.download_percent.set(value)
            elif kind == "release":
                self.release = value
                self.update_state = "idle"
                self.update_status.set("Hay una versión de escritorio disponible." if value
                                       else "GitHub no ofrece una versión más reciente para este canal.")
                if self.page == 3:
                    self.show_page(3)
            elif kind == "staged":
                self.staged = value
                self.update_state = "idle"
                self.update_status.set("Descarga verificada. La copia nueva está lista para abrirse.")
                if self.page == 3:
                    self.show_page(3)
                    self.open_update()
            elif kind == "update_error":
                self.update_state = "idle"
                self.update_status.set(f"No se pudo completar la actualización. {value}")
                if self.page == 3:
                    self.show_page(3)
        self.render_links()
        self.root.after(100, self.drain_events)

    def close(self):
        if self.flash_state == "writing" or self.update_state == "downloading":
            messagebox.showinfo("Operación en curso", "Espera a que termine antes de cerrar la consola.",
                                parent=self.root)
            return
        self.stop_monitors()
        self.root.destroy()
