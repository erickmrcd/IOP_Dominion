"""Form for editing the fields exposed by each built-in game template."""

import copy
from decimal import Decimal
import re
import tkinter as tk
from tkinter import ttk

from game_profiles import (MODE_DESCRIPTIONS, MODE_NAMES, POINT_IDS, preset,
                           rule_fields, validate_profile)


def display_number(value, milliseconds):
    return f"{Decimal(value) / 1000:f}" if milliseconds else str(value)


def read_number(value, milliseconds):
    value = value.strip()
    pattern = r"[0-9]{1,6}(?:[.,][0-9]{1,3})?" if milliseconds else r"[0-9]{1,6}"
    if not re.fullmatch(pattern, value):
        raise ValueError("Introduce un número válido. Los tiempos se indican en segundos.")
    return int(Decimal(value.replace(",", ".")) * 1000) if milliseconds else int(value)


class ProfileEditor:
    def __init__(self, owner, profile, new, save):
        self.window = tk.Toplevel(owner)
        self.window.title("IOP Dominion · " + ("Nuevo perfil" if new else "Editar perfil"))
        self.window.configure(bg="white")
        self.window.transient(owner)
        self.window.geometry(f"700x{min(740, owner.winfo_screenheight() - 115)}")
        self.window.minsize(630, 510)
        self.window.grab_set()
        self.save = save
        self.profile = copy.deepcopy(profile)
        self.name = tk.StringVar(value=f"{profile['name']} · Variante" if new else profile["name"])
        self.mode = tk.StringVar(value=MODE_NAMES[profile["mode"]])
        self.nodes = tk.StringVar(value=str(profile["points"]))
        self.error = tk.StringVar()
        self.fields = {}
        self.locations = []

        footer = tk.Frame(self.window, bg="#EFF2EF", padx=18, pady=12)
        footer.pack(side="bottom", fill="x")
        tk.Label(footer, textvariable=self.error, bg="#EFF2EF", fg="#8F3C20", justify="left",
                 wraplength=565).pack(anchor="w", fill="x")
        ttk.Button(footer, text="Guardar perfil", command=self.submit,
                   style="Primary.TButton").pack(side="right", pady=(5, 0))
        ttk.Button(footer, text="Cancelar", command=self.window.destroy).pack(side="right", padx=8, pady=(5, 0))

        scroll = ttk.Scrollbar(self.window)
        scroll.pack(side="right", fill="y")
        self.canvas = tk.Canvas(self.window, bg="white", highlightthickness=0, yscrollcommand=scroll.set)
        self.canvas.pack(side="left", fill="both", expand=True)
        scroll.configure(command=self.canvas.yview)
        body = tk.Frame(self.canvas, bg="white", padx=23, pady=18)
        frame_id = self.canvas.create_window((0, 0), window=body, anchor="nw")
        self.canvas.bind("<Configure>", lambda event: self.canvas.itemconfigure(frame_id, width=event.width))
        body.bind("<Configure>", lambda _: self.canvas.configure(scrollregion=self.canvas.bbox("all")))
        self.window.bind("<MouseWheel>", lambda event: self.canvas.yview_scroll(-int(event.delta / 120), "units"))
        self.window.bind("<Escape>", lambda _: self.window.destroy())

        self.caption(body, "Nuevo perfil de juego" if new else "Editar perfil de juego", 17).pack(anchor="w")
        self.caption(body, "Nombre del perfil").pack(anchor="w", pady=(14, 4))
        name = ttk.Entry(body, textvariable=self.name)
        name.pack(fill="x")
        name.focus_set()
        if new:
            name.selection_range(0, "end")
        selectors = tk.Frame(body, bg="white")
        selectors.pack(fill="x", pady=(15, 8))
        self.caption(selectors, "Plantilla").grid(row=0, column=0, sticky="w")
        self.caption(selectors, "Nodos físicos").grid(row=0, column=1, sticky="w", padx=12)
        templates = ttk.Combobox(selectors, state="readonly" if new else "disabled", width=24,
                                 values=list(MODE_NAMES.values()), textvariable=self.mode)
        templates.grid(row=1, column=0, sticky="w", pady=4)
        templates.bind("<<ComboboxSelected>>", self.change_mode)
        self.node_picker = ttk.Combobox(selectors, width=8, values=list(range(1, len(POINT_IDS) + 1)),
                                        textvariable=self.nodes)
        self.node_picker.grid(row=1, column=1, sticky="w", padx=12)
        self.rules = tk.Frame(body, bg="white")
        self.rules.pack(fill="x", pady=(5, 0))
        self.build_rules()

    @staticmethod
    def caption(parent, text, size=10, *, bold=True, **kwargs):
        return tk.Label(parent, text=text, bg="white", fg="#162C33", justify="left",
                        font=("Segoe UI", size, "bold" if bold else "normal"), **kwargs)

    def change_mode(self, _):
        mode = next(code for code, name in MODE_NAMES.items() if name == self.mode.get())
        old = self.profile["name"]
        self.profile = preset(mode)
        if self.name.get() == f"{old} · Variante":
            self.name.set(f"{self.profile['name']} · Variante")
        self.nodes.set(str(self.profile["points"]))
        self.build_rules()

    def build_rules(self):
        for child in self.rules.winfo_children():
            child.destroy()
        self.fields.clear()
        self.locations.clear()
        mode, values = self.profile["mode"], self.profile["rules"]
        self.node_picker.configure(state="disabled" if mode == 6 else "readonly")
        self.caption(self.rules, MODE_DESCRIPTIONS[mode], bold=False, wraplength=590).pack(anchor="w", pady=(0, 8))
        grid = tk.Frame(self.rules, bg="white")
        grid.pack(fill="x")
        grid.columnconfigure((0, 1), weight=1, uniform="fields")
        for index, (key, (title, _, _, _)) in enumerate(rule_fields(mode).items()):
            seconds = key.endswith("_ms")
            value = tk.StringVar(value=display_number(values[key], seconds))
            self.fields[key] = value
            row, column = divmod(index, 2)
            self.caption(grid, title + (" (s)" if seconds else "")).grid(
                row=row * 2, column=column, sticky="w", pady=(8, 3))
            ttk.Entry(grid, textvariable=value, width=19).grid(
                row=row * 2 + 1, column=column, sticky="w", pady=(0, 4))
        if mode == 5:
            self.mission_rules(values)

    def mission_rules(self, values):
        self.caption(self.rules, "Nombres de los bandos").pack(anchor="w", pady=(12, 4))
        armies = tk.Frame(self.rules, bg="white")
        armies.pack(fill="x")
        self.armies = [tk.StringVar(value=name) for name in values["army_names"]]
        for index, (name, value) in enumerate(zip(("USA (azul)", "ESP (rojo)"), self.armies)):
            self.caption(armies, name, bold=False).grid(row=0, column=index * 2, sticky="w", padx=(0, 6))
            ttk.Entry(armies, width=13, textvariable=value).grid(row=0, column=index * 2 + 1, padx=(0, 12))
        self.demo = tk.BooleanVar(value=values["demo"])
        ttk.Checkbutton(self.rules, text="Marcar credenciales como datos de demostración",
                        variable=self.demo).pack(anchor="w", pady=(9, 0))
        self.caption(self.rules, "Ubicaciones de la misión").pack(anchor="w", pady=(12, 3))
        self.caption(self.rules, "Nombres ASCII de hasta 16 caracteres. Las claves y coordenadas admiten ceros iniciales.",
                     bold=False, wraplength=565).pack(anchor="w", pady=(0, 5))
        self.rows = tk.Frame(self.rules, bg="white")
        self.rows.pack(fill="x")
        for column, title in enumerate(("Nombre", "Coordenadas", "Clave"), 1):
            self.caption(self.rows, title, size=9).grid(row=0, column=column, sticky="w", padx=(0, 8))
        actions = tk.Frame(self.rules, bg="white")
        actions.pack(fill="x", pady=(8, 1))
        self.add = ttk.Button(actions, text="Añadir ubicación", command=self.add_location)
        self.add.pack(side="left")
        self.remove = ttk.Button(actions, text="Quitar última", command=self.remove_location)
        self.remove.pack(side="left", padx=8)
        for point in values["points"]:
            self.add_location(point)

    def add_location(self, point=None):
        row = len(self.locations) + 1
        if row > 8:
            return
        point = point or {"name": f"P{row}", "coordinates": "", "password": ""}
        values = {key: tk.StringVar(value=value) for key, value in point.items()}
        cells = [self.caption(self.rows, str(row))]
        for key, width in (("name", 18), ("coordinates", 21), ("password", 12)):
            cells.append(ttk.Entry(self.rows, width=width, textvariable=values[key]))
        for column, widget in enumerate(cells):
            widget.grid(row=row, column=column, sticky="w", padx=(0, 8), pady=2)
        self.locations.append((values, cells))
        self.update_location_buttons()

    def remove_location(self):
        if len(self.locations) <= 1:
            return
        _, cells = self.locations.pop()
        for cell in cells:
            cell.destroy()
        self.update_location_buttons()

    def update_location_buttons(self):
        self.add.configure(state="normal" if len(self.locations) < 8 else "disabled")
        self.remove.configure(state="normal" if len(self.locations) > 1 else "disabled")

    def submit(self):
        try:
            mode = self.profile["mode"]
            values = {}
            for key, value in self.fields.items():
                try:
                    values[key] = read_number(value.get(), key.endswith("_ms"))
                except ValueError as error:
                    label = rule_fields(mode)[key][0]
                    raise ValueError(f"{label}. {error}") from error
            if mode == 5:
                values.update(demo=self.demo.get(), army_names=[value.get().strip() for value in self.armies],
                              points=[{key: value.get().strip() for key, value in row.items()}
                                      for row, _ in self.locations])
            profile = {"version": 1, "name": self.name.get().strip(), "mode": mode,
                       "points": int(self.nodes.get()), "rules": values}
            self.save(validate_profile(profile))
        except (ValueError, OSError) as error:
            self.error.set(str(error))
            return
        self.window.destroy()
