#!/usr/bin/env python3
import argparse
from emit_user_bundle import emit_user_bundle
import runpy
import sys
import tkinter as tk
import tkinter.ttk as ttk
import collections, hashlib, json, re, shutil, struct
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

def get_bundle_root() -> Path:
    if getattr(sys, "frozen", False) and hasattr(sys, "_MEIPASS"):
        meipass = Path(sys._MEIPASS)
        if (meipass / "toolkits").exists():
            return meipass
    if getattr(sys, "frozen", False):
        return Path(sys.executable).resolve().parent
    return Path(__file__).resolve().parent

ROOT = get_bundle_root()
TK = ROOT / "toolkits"

def resolve_suite(rel_subpath: str, fallback_abs: str) -> Path:
    bundled = TK / rel_subpath
    if bundled.exists():
        return bundled
    fb = Path(fallback_abs)
    return fb if fb.exists() else bundled

STUDIOS = [
    ("PlayStation Suite (PS1 • PSP • PS Vita • PS2 • PS3 • PS4 • PS5)",
     resolve_suite("PSRecomp-AutoToolkits/recomp_studio.py", r"D:\PSRecomp-AutoToolkits\recomp_studio.py"), "#1d4ed8"),
    ("Xbox Suite (Original Xbox • Xbox 360 • Xbox One Fat/S/X • Series X|S)",
     resolve_suite("XboxRecomp-AutoToolkits/xbox_studio.py", r"D:\XboxRecomp-AutoToolkits\xbox_studio.py"), "#15803d"),
    ("Nintendo Suite (NES • SNES • GB/GBA • N64 • DS/3DS • GC/Wii • Wii U • Switch 1/2)",
     resolve_suite("NintendoRecomp-AutoToolkits/nintendo_studio.py", r"D:\NintendoRecomp-AutoToolkits\nintendo_studio.py"), "#dc2626"),
    ("Sega Suite (Master System • Game Gear • Genesis • Sega CD • 32X • Saturn • Dreamcast)",
     resolve_suite("SegaRecomp-AutoToolkits/sega_studio.py", r"D:\SegaRecomp-AutoToolkits\sega_studio.py"), "#0284c7"),
    ("Win95/98/DOS & Arcade Suite (Men in Black Win98 • CPS-1/2/3 • Neo Geo • NAOMI • 3DO • Jaguar)",
     resolve_suite("Arcade-LegacyPC-AutoToolkits/dos-win9x-recomp/win9x_dos_autotoolkit.py",
                   r"D:\Arcade-LegacyPC-AutoToolkits\dos-win9x-recomp\win9x_dos_autotoolkit.py"), "#7c3aed"),
]

def detect_family_router(target: Path) -> Path:
    ext = target.suffix.lower()
    if ext in (".vpk", ".pkg", ".pbp", ".cso"):
        return STUDIOS[0][1]
    if ext in (".xbe", ".xex", ".xvc", ".msixvc"):
        return STUDIOS[1][1]
    if ext in (".nes", ".sfc", ".smc", ".gb", ".gbc", ".gba", ".z64", ".n64", ".v64", ".nds", ".3ds", ".cci", ".cia", ".dol", ".rvz", ".wbfs", ".rpx", ".wud", ".wux", ".nsp", ".xci", ".nro"):
        return STUDIOS[2][1]
    if ext in (".sms", ".gg", ".md", ".gen", ".smd", ".32x", ".gdi", ".cdi"):
        return STUDIOS[3][1]
    if ext in (".exe", ".com", ".bat", ".j64", ".zip"):
        if target.is_file() and target.read_bytes()[:8].startswith(b"PS-X EXE"):
            return STUDIOS[0][1]
        return STUDIOS[4][1]
    if target.is_file():
        head = target.read_bytes()[:8192]
        if head.startswith((b"PS-X EXE", b"SCE\x00", b"\x7fELF")):
            return STUDIOS[0][1]
        if b"XBEH" in head or b"XEX2" in head:
            return STUDIOS[1][1]
        if b"SEGA" in head:
            return STUDIOS[3][1]
    return STUDIOS[0][1]

def launch_gui():
    root = tk.Tk()
    root.title("OmniRecomp Hub — All-in-One Cross-Platform Static Recompilation Suite")
    root.geometry("680x440")

    default_out = Path.home() / "OmniRecomp_Output"
    in_var = tk.StringVar()
    out_var = tk.StringVar(value=str(default_out))
    build_var = tk.BooleanVar(value=True)
    status_var = tk.StringVar(value=f"Ready ({len(STUDIOS)} Suites Bundled)")

    def run_in_process(script: Path, extra_args: list[str]):
        if not script.exists():
            messagebox.showerror("Missing Studio Script", f"Could not locate:\n{script}")
            return
        status_var.set(f"Opened: {script.name}")
        old_argv = sys.argv[:]
        _OrigTk = tk.Tk
        def _ChildToplevel(*a, **kw):
            win = tk.Toplevel()
            win.mainloop = lambda: None
            return win
        tk.Tk = _ChildToplevel
        try:
            sys.argv = [str(script)] + extra_args
            runpy.run_path(str(script), run_name="__main__")
        except SystemExit:
            pass
        except Exception as exc:
            messagebox.showerror("Studio Error", f"Error running {script.name}:\n{exc}")
        finally:
            tk.Tk = _OrigTk
            sys.argv = old_argv

    def quick_auto_recomp():
        p = filedialog.askopenfilename(title="Select Any Console ROM, ISO, Package, or Win98 EXE")
        if not p:
            return
        in_var.set(p)
        target = Path(p).resolve()
        router = detect_family_router(target)
        args = ["-i", str(target), "-o", out_var.get()]
        if build_var.get():
            args.append("--build")
        run_in_process(router, args)
        emit_user_bundle(Path(out_var.get()), target.stem)
        messagebox.showinfo("Auto-Recompilation Complete", f"Processed {target.name}!\nOutput saved to:\n{out_var.get()}")

    tk.Label(root, text="Quick Auto-Detect Any Game (35+ Consoles, Handhelds, Arcade & Win95/98):", font=("Segoe UI", 10, "bold")).pack(anchor="w", padx=16, pady=(12, 2))
    f_top = tk.Frame(root)
    f_top.pack(fill="x", padx=16)
    tk.Entry(f_top, textvariable=in_var).pack(side="left", fill="x", expand=True)
    tk.Button(f_top, text="Browse & Auto-Recompile", command=quick_auto_recomp, bg="#0f172a", fg="white").pack(side="right", padx=(6, 0))

    f_opt = tk.Frame(root)
    f_opt.pack(fill="x", padx=16, pady=(4, 8))
    tk.Label(f_opt, text="Output:").pack(side="left")
    tk.Entry(f_opt, textvariable=out_var, width=42).pack(side="left", padx=6)
    tk.Checkbutton(f_opt, text="Auto-Build CMake", variable=build_var).pack(side="left")

    tk.Label(root, text="Or Open a Dedicated Console Family Studio:", font=("Segoe UI", 10, "bold")).pack(anchor="w", padx=16, pady=(6, 4))
    for label, script, color in STUDIOS:
        tk.Button(root, text=label, command=lambda s=script: run_in_process(s, []), height=2, bg=color, fg="white").pack(fill="x", padx=16, pady=3)

    tk.Label(root, textvariable=status_var, fg="#475569", anchor="w").pack(fill="x", padx=16, pady=(6, 4))
    root.mainloop()

def main():
    if len(sys.argv) == 1:
        launch_gui()
        return
    parser = argparse.ArgumentParser(description="OmniRecomp All-in-One Cross-Platform CLI Router")
    parser.add_argument("--input", "-i", required=True)
    parser.add_argument("--out", "-o", required=True)
    parser.add_argument("--build", action="store_true")
    args = parser.parse_args()

    target = Path(args.input).resolve()
    router = detect_family_router(target)
    print(f"[OMNIRECOMP] Auto-routed {target.name} -> {router}")
    sys.argv = [str(router), "-i", str(target), "-o", args.out] + (["--build"] if args.build else [])
    runpy.run_path(str(router), run_name="__main__")
    emit_user_bundle(Path(args.out), target.stem)

if __name__ == "__main__":
    main()




