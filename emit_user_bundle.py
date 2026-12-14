#!/usr/bin/env python3
import sys
from pathlib import Path

def emit_user_bundle(out_dir: Path, title: str = "RecompiledGame"):
    out_dir.mkdir(parents=True, exist_ok=True)
    (out_dir / "HOW_TO_PLAY.txt").write_text(
        f"============================================================\n"
        f"  {title} — Static Recompilation Build & Controls Guide\n"
        f"============================================================\n\n"
        f"1. BUILD & RUN:\n"
        f"   - Windows : Double-click Build_And_Run.bat (or run build\\Release\\*.exe)\n"
        f"   - macOS   : Run ./build_and_run.sh in Terminal\n"
        f"   - Linux   : Run ./build_and_run.sh in Terminal\n\n"
        f"2. CONTROLLER SUPPORT (Plug & Play):\n"
        f"   - PlayStation DualSense / DualShock 4 (Adaptive Triggers, Haptics, Lightbar)\n"
        f"   - Xbox One / Series X|S Controllers (Impulse Triggers)\n"
        f"   - Nintendo Switch Pro / Dual Joy-Con / Joy-Con 2 Mouse-Mode / GameCube USB Adapter\n"
        f"   - Sega 6-Button USB/BT / Saturn 3D Pad / Dreamcast Controller + VMU\n\n"
        f"3. HOTKEYS & FEATURES:\n"
        f"   - F2 : Tap / Swap Virtual Amiibo NFC Tag (3DS / Wii U / Switch / Switch 2)\n"
        f"   - F5 : Quick-Save State  |  F9 : Quick-Load State\n"
        f"   - Coverage & Fault Report : Open *_coverage_report.html in your browser\n",
        encoding="utf-8",
    )
    (out_dir / "Build_And_Run.bat").write_text(
        "@echo off\ncd /d \"%~dp0\"\ncmake -S . -B build\ncmake --build build --config Release\nfor %%f in (build\\Release\\*.exe) do \"%%f\"\npause\n",
        encoding="ascii",
    )
    sh = "#!/usr/bin/env bash\nset -e\ncd \"$(dirname \"$0\")\"\ncmake -S . -B build\ncmake --build build --config Release\nfind build -maxdepth 2 -type f -perm -111 ! -name \"*.so\" ! -name \"*.dylib\" -exec {} +\n"
    (out_dir / "build_and_run.sh").write_bytes(sh.encode("utf-8"))

if __name__ == "__main__":
    if len(sys.argv) > 1:
        emit_user_bundle(Path(sys.argv[1]), sys.argv[2] if len(sys.argv) > 2 else "RecompiledGame")
