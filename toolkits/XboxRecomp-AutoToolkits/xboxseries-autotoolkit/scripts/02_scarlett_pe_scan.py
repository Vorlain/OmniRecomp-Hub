#!/usr/bin/env python3
import argparse
import json
import re
from pathlib import Path

SCARLETT_DLLS = [
    b"d3d12_xs.dll", b"d3d12_x.dll", b"xg_xs.dll", b"dstorage_xs.dll",
    b"xaudio2_9.dll", b"xgameruntime.dll", b"kernelx.dll",
]

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", required=True)
    args = parser.parse_args()

    proj = Path(args.project)
    work = proj / "work"
    pe_bytes = (work / "pe" / "Game.exe").read_bytes()

    detected_dlls = [dll.decode("ascii") for dll in SCARLETT_DLLS if re.search(re.escape(dll), pe_bytes, re.IGNORECASE)]
    dxil_count = pe_bytes.count(b"DXIL")
    mesh_shader_refs = len(re.findall(b"DispatchMesh", pe_bytes, re.IGNORECASE))
    dxr_refs = len(re.findall(b"TraceRay|BuildRaytracingAccelerationStructure", pe_bytes, re.IGNORECASE))

    scan = {
        "scarlett_imports": detected_dlls,
        "dxil_shader_containers": dxil_count,
        "mesh_shader_refs": mesh_shader_refs,
        "dxr_raytracing_refs": dxr_refs,
    }
    (work / "xboxseries_scan.json").write_text(json.dumps(scan, indent=2), encoding="utf-8")
    print(f"[OK] Scanned Scarlett PE -> Imports={detected_dlls} | DXIL={dxil_count} | Mesh={mesh_shader_refs} | DXR={dxr_refs}")

if __name__ == "__main__":
    main()
