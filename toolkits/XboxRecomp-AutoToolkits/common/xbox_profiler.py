#!/usr/bin/env python3
import argparse
import json
from collections import Counter
from pathlib import Path

def main():
    parser = argparse.ArgumentParser(description="Universal Xbox Trace-Feedback & HTML Fault/Coverage Reporter")
    parser.add_argument("--project", "-p", required=True, help="Generated Xbox recompilation project directory")
    args = parser.parse_args()

    proj = Path(args.project).resolve()
    trace_file = proj / "xbox_trace_misses.jsonl"
    events = []
    if trace_file.exists():
        for line in trace_file.read_text(encoding="utf-8").splitlines():
            if line.strip():
                events.append(json.loads(line))

    counts = Counter(e["kind"] for e in events)
    new_indirect_pcs = sorted({int(e["pc"], 16) for e in events if e["kind"] == "indirect_jump"})

    fed_back = 0
    work_dir = proj / "work"
    if work_dir.exists():
        for fn_json in work_dir.glob("*functions*.json"):
            funcs = json.loads(fn_json.read_text(encoding="utf-8"))
            known = {f["start"] for f in funcs}
            for pc in new_indirect_pcs:
                if pc not in known:
                    funcs.append({"name": f"xbox_sub_traced_{pc:08X}", "start": pc, "end": pc + 4, "insn_count": 1})
                    fed_back += 1
            funcs.sort(key=lambda f: f["start"])
            fn_json.write_text(json.dumps(funcs, indent=2), encoding="utf-8")

    rows = "\n".join(
        f"<tr><td>{e['console']}</td><td>{e['kind']}</td><td><code>{e['pc']}</code></td><td><code>{e['detail']}</code></td></tr>"
        for e in events[:500]
    ) or '<tr><td colspan="4">No runtime faults or missing symbols recorded yet.</td></tr>'

    html = f"""<!doctype html>
<html><head><meta charset="utf-8"><title>XboxRecomp Fault &amp; Coverage Dashboard</title>
<style>body{{font-family:system-ui,sans-serif;background:#0b1120;color:#e2e8f0;padding:24px}}
h1{{color:#22c55e}}table{{border-collapse:collapse;width:100%}}th,td{{border:1px solid #1e293b;padding:8px;text-align:left}}
th{{background:#14532d;color:#f0fdf4}}</style></head>
<body><h1>XboxRecomp Fault &amp; Coverage Dashboard</h1>
<p>Total Unique Events: <b>{len(events)}</b> | Breakdown: {dict(counts)} | Indirect Targets Fed Back: <b>{fed_back}</b></p>
<table><tr><th>Console</th><th>Event Type</th><th>PC / Address</th><th>Opcode / Ordinal / Import</th></tr>{rows}</table>
</body></html>"""

    report_path = proj / "xbox_coverage_report.html"
    report_path.write_text(html, encoding="utf-8")
    print(f"[OK] Generated {report_path.name} ({len(events)} events, {fed_back} indirect targets fed back).")

if __name__ == "__main__":
    main()
