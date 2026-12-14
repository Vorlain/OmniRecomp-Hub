#!/usr/bin/env python3
import argparse
import json
import shutil
import struct
from pathlib import Path

XEX2_MAGIC = b"XEX2"

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", required=True)
    parser.add_argument("--out", required=True)
    args = parser.parse_args()

    src = Path(args.input).resolve()
    proj = Path(args.out).resolve()
    work = proj / "work"
    work.mkdir(parents=True, exist_ok=True)

    xex_out = work / "default.xex"
    if src.is_dir():
        cand = src / "default.xex"
        if not cand.exists():
            matches = list(src.rglob("*.xex"))
            if not matches:
                raise RuntimeError(f"No .xex found in {src}")
            cand = matches[0]
        shutil.copy2(cand, xex_out)
    else:
        raw = src.read_bytes()
        if raw[:4] == XEX2_MAGIC:
            shutil.copy2(src, xex_out)
        else:
            idx = raw.find(XEX2_MAGIC)
            if idx == -1:
                raise RuntimeError(f"Could not locate XEX2 payload inside {src}")
            xex_out.write_bytes(raw[idx:])

    data = xex_out.read_bytes()
    if len(data) < 0x18 or data[:4] != XEX2_MAGIC:
        raise RuntimeError("Invalid XEX2 header")

    module_flags, pe_offset, _, cert_offset, opt_hdr_count = struct.unpack(">IIIII", data[4:24])
    base_addr = 0x82000000
    entry_va = 0x82010000
    title_id = src.stem

    for i in range(min(opt_hdr_count, 64)):
        off = 24 + i * 8
        if off + 8 > len(data):
            break
        key, val = struct.unpack(">II", data[off : off + 8])
        if key == 0x00010100:  # XEX_HEADER_ENTRY_POINT
            entry_va = val
        elif key == 0x00010201:  # XEX_HEADER_IMAGE_BASE_ADDRESS
            base_addr = val
        elif key == 0x00040006 and val + 16 <= len(data):  # XEX_HEADER_EXECUTION_INFO
            tid = struct.unpack(">I", data[val + 12 : val + 16])[0]
            if tid:
                title_id = f"{tid:08X}"

    pe_payload = data[pe_offset:] if 0 < pe_offset < len(data) else data[0x18:]
    (work / "xex_payload.bin").write_bytes(pe_payload)

    meta = {
        "title_id": title_id,
        "base_addr": base_addr,
        "entry_va": entry_va,
        "pe_offset": pe_offset,
        "payload_size": len(pe_payload),
    }
    (work / "xex_meta.json").write_text(json.dumps(meta, indent=2), encoding="utf-8")
    print(f"[OK] Ingested Xbox 360 XEX2 ({title_id}) | Base=0x{base_addr:08X} | Entry=0x{entry_va:08X}")

if __name__ == "__main__":
    main()
