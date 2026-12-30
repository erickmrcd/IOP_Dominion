"""Shared visual theme for the Windows console and its profile editor."""

from pathlib import Path
import tkinter as tk
from tkinter import ttk


BG = "#E8E6DA"
PAPER = "#F8F5EA"
INK = "#272C23"
MUTED = "#535A4E"
BORDER = "#CBC8B6"
NAV = "#262C24"
NAV_ACTIVE = "#3B4535"
NAV_LIGHT = "#DDDCCE"
NAV_MUTED = "#BFC4B0"
SAND = "#E0BE77"
OLIVE = "#425636"
TINT = "#ECE9DB"
SELECTION = "#DFE4D2"
ERROR = "#873D27"
WARNING = "#F4E6C7"
WARNING_INK = "#634C28"
FONT = "Segoe UI"
MONO = "Consolas"


def wordmark_path():
    local = Path(__file__).with_name("iberian_ops.png")
    if local.is_file():
        return local
    return Path(__file__).resolve().parents[2] / "android/DominionControl/app/src/main/res/drawable-nodpi/iberian_ops.png"


def style(root):
    root.configure(background=BG)
    root.option_add("*Font", (FONT, 10))
    theme = ttk.Style(root)
    theme.theme_use("clam")
    theme.configure(".", font=(FONT, 10), background=PAPER, foreground=INK)
    theme.configure("TButton", padding=(12, 8), borderwidth=1, relief="flat",
                    background=TINT, foreground=INK, bordercolor=BORDER)
    theme.map("TButton", background=[("pressed", BORDER), ("active", "#DEDCCB")],
              bordercolor=[("focus", OLIVE)], foreground=[("disabled", MUTED)])
    theme.configure("Primary.TButton", background=OLIVE, foreground=PAPER, bordercolor=OLIVE,
                    font=(FONT, 10, "bold"))
    theme.map("Primary.TButton", background=[("disabled", SELECTION), ("active", "#33442B")],
              bordercolor=[("focus", "#715326")], foreground=[("disabled", MUTED)])
    theme.configure("TCombobox", padding=6, fieldbackground=PAPER, arrowcolor=OLIVE, bordercolor=BORDER)
    theme.map("TCombobox", fieldbackground=[("readonly", PAPER)], foreground=[("readonly", INK)],
              bordercolor=[("focus", OLIVE)], selectbackground=[("readonly", PAPER)],
              selectforeground=[("readonly", INK)])
    theme.configure("TEntry", padding=5, bordercolor=BORDER, fieldbackground=PAPER)
    theme.map("TEntry", bordercolor=[("focus", OLIVE)])
    theme.configure("Treeview", rowheight=31, fieldbackground=PAPER, borderwidth=0)
    theme.configure("Treeview.Heading", padding=(7, 6), font=(FONT, 9, "bold"),
                    background=TINT, borderwidth=0)
    theme.map("Treeview", background=[("selected", SELECTION)], foreground=[("selected", INK)])
    theme.configure("Horizontal.TProgressbar", background=OLIVE, troughcolor=SELECTION,
                    bordercolor=SELECTION, lightcolor=OLIVE, darkcolor=OLIVE)
    theme.configure("TScrollbar", background=TINT, troughcolor=PAPER, bordercolor=BORDER)


def label(parent, text="", *, bg=PAPER, fg=INK, size=10, bold=False, family=FONT, **options):
    return tk.Label(parent, text=text, background=bg, foreground=fg,
                    font=(family, size, "bold" if bold else "normal"), justify="left", **options)


def card(parent, bg=PAPER, padding=23):
    return tk.Frame(parent, bg=bg, padx=padding, pady=padding,
                    highlightthickness=1, highlightbackground=BORDER if bg == PAPER else bg)


def button(parent, text, command, primary=False, **options):
    return ttk.Button(parent, text=text, command=command,
                      style="Primary.TButton" if primary else "TButton", **options)


def wordmark(parent):
    original = tk.PhotoImage(master=parent, file=str(wordmark_path()))
    mark = tk.PhotoImage(master=parent)
    # Frame the horizontal wordmark inside the square reference at display time.
    mark.tk.call(str(mark), "copy", str(original), "-from", 50, 260, 590, 380, "-subsample", 3, 3)
    view = tk.Label(parent, image=mark, bg="#000000", borderwidth=0, highlightthickness=0)
    view.image = mark
    return view
