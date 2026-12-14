#!/usr/bin/env python3
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SCRIPTS = ROOT / "scripts"
PROFILER = ROOT.parent / "common" / "xbox_profiler.py"

def run_step(script_path: Path, args: list[str]):
    print(f"\n{'='*60}\n[XBOX ONE PIPELINE] Running {script_path.name}\n{'='*60}")
    res = subprocess.run([sys.executable, str(script_path)] + args)
    if res.returncode != 0:
        sys.exit(res.returncode)

def main():
    parser = argparse.ArgumentParser(description="Xbox One (Fat / One S / One X) Era PE Static Re-Linker")
    parser.add_argument("--input", "-i", required=True, help="Path to unpacked Xbox One folder, .xvc/.msixvc, or Game.exe")
    parser.add_argument("--out", "-o", required=True, help="Output recompilation project directory")
    parser.add_argument("--profile", default="auto", choices=["auto", "fat", "ones", "onex"], help="Target Xbox One hardware profile")
    parser.add_argument("--esram-remap", action="store_true", default=True, help="Remap 32MB ESRAM allocations to committed GPU heap")
    parser.add_argument("--fps-boost", action="store_true", default=True, help="Patch 30 FPS Present/FrameInterval locks to 60/120 FPS")
    parser.add_argument("--build", action="store_true", help="Configure & build CMake project")
    args = parser.parse_args()

    out_dir = Path(args.out).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    run_step(SCRIPTS / "01_ingest_xvc_era.py", ["--input", args.input, "--out", str(out_dir), "--profile", args.profile])
    run_step(SCRIPTS / "02_era_pe_import_scan.py", ["--project", str(out_dir)])

    relink_args = ["--project", str(out_dir)]
    if args.esram_remap:
        relink_args.append("--esram-remap")
    if args.fps_boost:
        relink_args.append("--fps-boost")
    run_step(SCRIPTS / "03_relink_era_dx12.py", relink_args)

    build_args = ["--project", str(out_dir)]
    if args.build:
        build_args.append("--build")
    run_step(SCRIPTS / "04_scaffold_build.py", build_args)
    if PROFILER.exists():
        run_step(PROFILER, ["--project", str(out_dir)])
    print(f"\n[DONE] Xbox One Recompilation Project ready at: {out_dir}")

if __name__ == "__main__":
    main()
