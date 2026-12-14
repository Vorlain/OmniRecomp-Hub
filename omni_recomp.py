#!/usr/bin/env python3
import argparse
import shutil
import subprocess
import sys
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox

def get_app_root() -> Path:
    if getattr(sys, "frozen", False):
        return Path(sys.executable).resolve().parent
    return Path(__file__).resolve().parent

def get_python_bin() -> str:
    if not getattr(sys, "frozen", False):
        return sys.executable
    py = shutil.which("python") or shutil.which("python3")
    return py if py else "python"

ROOT = get_app_root()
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

    in_var = tk.StringVar()
    out_var = tk.StringVar(value=str(ROOT / "_local_tests" / "omni_recomp_out"))
    build_var = tk.BooleanVar(value=True)
    status_var = tk.StringVar(value=f"Root: {ROOT}")

    def spawn_script(script: Path, extra_args: list[str]):
        if not script.exists():
            messagebox.showerror("Missing Studio Script", f"Could not locate:\n{script}\n\nMake sure the 'toolkits' folder is next to OmniRecompLauncher.exe.")
            return
        py_bin = get_python_bin()
        cmd = [py_bin, str(script)] + extra_args
        status_var.set(f"Launching: {script.name}...")
        try:
            subprocess.Popen(cmd, cwd=str(script.parent))
        except Exception as exc:
            messagebox.showerror("Launch Failed", f"Failed to run:\n{' '.join(cmd)}\n\nError: {exc}")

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
        spawn_script(router, args)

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
        tk.Button(root, text=label, command=lambda s=script: spawn_script(s, []), height=2, bg=color, fg="white").pack(fill="x", padx=16, pady=3)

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
    cmd = [get_python_bin(), str(router), "-i", str(target), "-o", args.out]
    if args.build:
        cmd.append("--build")
    sys.exit(subprocess.run(cmd, cwd=str(router.parent)).returncode)

if __name__ == "__main__":
    main()
