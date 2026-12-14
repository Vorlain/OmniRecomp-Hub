#!/usr/bin/env python3
import argparse
import json
from collections import Counter
from pathlib import Path

def main():
    parser = argparse.ArgumentParser(description="Universal Nintendo Trace-Feedback & HTML Fault/Coverage Dashboard")
    parser.add_argument("--project", "-p", required=True)
    args = parser.parse_args()

    proj = Path(args.project).resolve()
    trace_file = proj / "nintendo_trace_misses.jsonl"
    events = [json.loads(l) for l in trace_file.read_text(encoding="utf-8").splitlines() if l.strip()] if trace_file.exists() else []

    counts = Counter(e["kind"] for e in events)
    rows = "\n".join(
        f"<tr><td>{e['system']}</td><td>{e['kind']}</td><td><code>{e['pc']}</code></td><td><code>{e['detail']}</code></td></tr>"
        for e in events[:500]
    ) or '<tr><td colspan="4">No runtime faults or missing symbols recorded yet.</td></tr>'

    html = f"""<!doctype html>
<html><head><meta charset="utf-8"><title>NintendoRecomp Fault &amp; Coverage Dashboard</title>
<style>body{{font-family:system-ui,sans-serif;background:#111827;color:#f3f4f6;padding:24px}}
h1{{color:#ef4444}}table{{border-collapse:collapse;width:100%}}th,td{{border:1px solid #374151;padding:8px;text-align:left}}
th{{background:#991b1b;color:#fef2f2}}</style></head>
<body><h1>NintendoRecomp Fault &amp; Coverage Dashboard</h1>
<p>Total Unique Events: <b>{len(events)}</b> | Breakdown: {dict(counts)}</p>
<table><tr><th>System</th><th>Event Type</th><th>PC / Address</th><th>Opcode / Service / Symbol</th></tr>{rows}</table>
</body></html>"""

    report_path = proj / "nintendo_coverage_report.html"
    report_path.write_text(html, encoding="utf-8")
    print(f"[OK] Generated {report_path.name} ({len(events)} events).")

if __name__ == "__main__":
    main()
