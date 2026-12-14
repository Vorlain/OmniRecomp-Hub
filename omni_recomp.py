#!/usr/bin/env python3
import subprocess
import sys
import tkinter as tk
from pathlib import Path
from tkinter import messagebox

STUDIOS = [
    ("PlayStation Suite (PS1 • PSP • PS Vita • PS2 • PS3 • PS4 • PS5)", Path(r"D:\PSRecomp-AutoToolkits\recomp_studio.py"), "#1d4ed8"),
    ("Xbox Suite (Original Xbox • Xbox 360 • Xbox One Fat/S/X • Series X|S)", Path(r"D:\XboxRecomp-AutoToolkits\xbox_studio.py"), "#15803d"),
    ("Nintendo Suite (NES • SNES • GB/GBA • N64 • DS/3DS • GC/Wii • Wii U • Switch 1/2)", Path(r"D:\NintendoRecomp-AutoToolkits\nintendo_studio.py"), "#dc2626"),
    ("Sega Suite (Master System • Game Gear • Genesis • Sega CD • 32X • Saturn • Dreamcast)", Path(r"D:\SegaRecomp-AutoToolkits\sega_studio.py"), "#0284c7"),
    ("Win95/98/DOS & Arcade Suite (Men in Black Win98 • CPS-1/2/3 • Neo Geo • NAOMI • 3DO • Jaguar)", Path(r"D:\Arcade-LegacyPC-AutoToolkits\dos-win9x-recomp\win9x_dos_autotoolkit.py"), "#7c3aed"),
]

def launch(script: Path):
    if not script.exists():
        messagebox.showerror("Not Found", f"Studio script not found:\n{script}")
        return
    subprocess.Popen([sys.executable, str(script)])

root = tk.Tk()
root.title("OmniRecomp Master Hub — Complete 35+ Platform Static Recompilation Suite")
root.geometry("640x330")

tk.Label(root, text="Select Your Target Console Family / Legacy PC Studio:", font=("Segoe UI", 11, "bold")).pack(pady=(14, 8))
for label, script, color in STUDIOS:
    tk.Button(root, text=label, command=lambda s=script: launch(s), height=2, bg=color, fg="white").pack(fill="x", padx=18, pady=4)

root.mainloop()
