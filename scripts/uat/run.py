#!/usr/bin/env python3
"""Validate stable UAT scenarios or prepare an unexecuted run checklist.

MIT License (see: LICENSE)
Copyright (C) 2026 Tomaz Stih
"""
import argparse
from datetime import datetime, timezone
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
SCENARIO = re.compile(r"^### (UAT-[A-Z]+-\d{3}) — (.+)$", re.M)


def catalogue():
    """Load scenario headings and reject duplicate identities."""
    found = []
    ids = set()
    for path in sorted((ROOT / "docs/uat").glob("*.md")):
        for identity, title in SCENARIO.findall(path.read_text()):
            if identity in ids:
                raise ValueError(f"Duplicate UAT scenario: {identity}")
            ids.add(identity)
            found.append((identity, title, path.relative_to(ROOT)))
    if not found:
        raise ValueError("No UAT scenarios found")
    return found


def main():
    """Write fresh NOT RUN records without changing acceptance evidence."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--backend")
    args = parser.parse_args()
    cases = catalogue()
    if args.check:
        print(f"Validated {len(cases)} unique UAT scenarios")
        return
    if not args.backend or not re.fullmatch(r"[a-z0-9][a-z0-9-]*", args.backend):
        parser.error("--backend requires a lowercase backend identifier")
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    dirty = bool(subprocess.check_output(["git", "status", "--porcelain"], cwd=ROOT, text=True))
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    directory = ROOT / "build/uat" / f"{stamp}-{args.backend}"
    directory.mkdir(parents=True)
    lines = [f"# UAT run: {args.backend}", "", f"Revision: `{revision}`; dirty: {dirty}.",
             "", "Tester: TODO; OS/desktop: TODO; theme/scaling: TODO.",
             "Build and automated checks: TODO. Manual execution: NOT RUN.", ""]
    for identity, title, source in cases:
        lines.extend([f"## {identity} — {title}", "", f"Scenario: `{source}`.",
                      "Result: NOT RUN. Observations/evidence: TODO.", ""])
    report = directory / "results.md"
    report.write_text("\n".join(lines))
    print(report.relative_to(ROOT))


if __name__ == "__main__":
    main()
