#!/usr/bin/env python3
import argparse
import json
import struct
from pathlib import Path

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--project", required=True)
    parser.add_argument("--res-scale", type=int, default=3)
    args = parser.parse_args()

    proj = Path(args.project)
    work = proj / "work"
    xbe_bytes = (work / "default.xbe").read_bytes()

    nv2a_vp_hits = xbe_bytes.count(b"\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x01\x00\x00\x00")
    fb_sites = 0
    pos = 0
    needle = struct.pack("<II", 640, 480)
    while True:
        idx = xbe_bytes.find(needle, pos)
        if idx == -1:
            break
        fb_sites += 1
        pos = idx + 4

    report = {
        "nv2a_shader_candidates": nv2a_vp_hits,
        "fb_640x480_descriptors": fb_sites,
        "target_resolution": f"{640 * args.res_scale}x{480 * args.res_scale}",
    }
    (work / "xbe_scan.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(f"[OK] Scanned XBE -> {fb_sites} 640x480 descriptors (scaled to {report['target_resolution']}).")

if __name__ == "__main__":
    main()
