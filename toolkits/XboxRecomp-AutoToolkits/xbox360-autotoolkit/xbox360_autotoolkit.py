#!/usr/bin/env python3
import argparse
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
SCRIPTS = ROOT / "scripts"
PROFILER = ROOT.parent / "common" / "xbox_profiler.py"

def run_step(script_path: Path, args: list[str]):
    print(f"\n{'='*60}\n[XBOX 360 PIPELINE] Running {script_path.name}\n{'='*60}")
    res = subprocess.run([sys.executable, str(script_path)] + args)
    if res.returncode != 0:
        sys.exit(res.returncode)

def main():
    parser = argparse.ArgumentParser(description="Xbox 360 (Xenon PPC + VMX128 + Xenos) Static Recompiler")
    parser.add_argument("--input", "-i", required=True, help="Path to default.xex, extracted folder, or .iso")
    parser.add_argument("--out", "-o", required=True, help="Output recompilation project directory")
    parser.add_argument("--vmx128-simd", action="store_true", default=True, help="Lift 128-reg VMX128 to AVX2/NEON")
    parser.add_argument("--aot-xenos", action="store_true", default=True, help="Carve & AOT compile Xenos shaders to SPIR-V")
    parser.add_argument("--build", action="store_true", help="Configure & build CMake project")
    args = parser.parse_args()

    out_dir = Path(args.out).resolve()
    out_dir.mkdir(parents=True, exist_ok=True)

    run_step(SCRIPTS / "01_ingest_xex2.py", ["--input", args.input, "--out", str(out_dir)])
    run_step(SCRIPTS / "02_xenon_cfg_ordinals.py", ["--project", str(out_dir)])

    lift_args = ["--project", str(out_dir)]
    if args.vmx128_simd:
        lift_args.append("--vmx128-simd")
    if args.aot_xenos:
        lift_args.append("--aot-xenos")
    run_step(SCRIPTS / "03_lift_xenon_xenos.py", lift_args)

    build_args = ["--project", str(out_dir)]
    if args.build:
        build_args.append("--build")
    run_step(SCRIPTS / "04_scaffold_build.py", build_args)
    if PROFILER.exists():
        run_step(PROFILER, ["--project", str(out_dir)])
    print(f"\n[DONE] Xbox 360 Recompilation Project ready at: {out_dir}")

if __name__ == "__main__":
    main()
