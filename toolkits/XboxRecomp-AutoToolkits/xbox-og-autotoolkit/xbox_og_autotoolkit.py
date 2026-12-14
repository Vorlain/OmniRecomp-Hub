#!/usr/bin/env python3
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SCRIPTS = ROOT / "scripts"
PROFILER = ROOT.parent / "common" / "xbox_profiler.py"

def run_step(script_path: Path, args: list[str]):
    print(f"\n{'='*60}\n[XBOX OG PIPELINE] Running {script_path.name}\n{'='*60}")
    res = subprocess.run([sys.executable, str(script_path)] + args)
    if res.returncode != 0:
        sys.exit(res.returncode)

def main():
    parser = argparse.ArgumentParser(description="Original Xbox (.XBE / XISO) Static Re-Linker & Auto-Toolkit")
    parser.add_argument("--input", "-i", required=True, help="Path to default.xbe, extracted folder, or .iso (XISO)")
    parser.add_argument("--out", "-o", required=True, help="Output recompilation project directory")
    parser.add_argument("--res-scale", type=int, default=3, choices=[1, 2, 3, 4], help="NV2A resolution multiplier (1x=480p .. 4x=4K)")
    parser.add_argument("--widescreen", action="store_true", default=True, help="Inject 16:9 widescreen FOV/aspect patch")
    parser.add_argument("--build", action="store_true", help="Configure & build CMake project")
    args = parser.parse_args()

    out_dir = Path(args.out).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    run_step(SCRIPTS / "01_ingest_xbe_xiso.py", ["--input", args.input, "--out", str(out_dir)])
    run_step(SCRIPTS / "02_xbe_kernel_nv2a_scan.py", ["--project", str(out_dir), "--res-scale", str(args.res_scale)])

    build_args = ["--project", str(out_dir), "--res-scale", str(args.res_scale)]
    if args.widescreen:
        build_args.append("--widescreen")
    if args.build:
        build_args.append("--build")
    run_step(SCRIPTS / "03_scaffold_build.py", build_args)
    if PROFILER.exists():
        run_step(PROFILER, ["--project", str(out_dir)])
    print(f"\n[DONE] Original Xbox Recompilation Project ready at: {out_dir}")

if __name__ == "__main__":
    main()
