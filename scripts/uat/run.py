#!/usr/bin/env python3
"""Validate stable UAT scenarios or prepare an unexecuted run checklist.

The backend registry and scenario catalogue live in docs/uat/. Every scenario
declares the backends it applies to; a checklist contains only those.

MIT License (see: LICENSE)
Copyright (C) 2026 Tomaz Stih
"""
import argparse
from datetime import datetime, timezone
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
UAT = ROOT / "docs/uat"
SCENARIO = re.compile(r"^### (UAT-([A-Z]+)-\d{3}) — (.+)$", re.M)
REGISTRY_ROW = re.compile(r"^\| `([a-z0-9-]+)` \| (.+?) \| (.+?) \| (.+?) \|$", re.M)


def registry():
    """Return backend IDs mapped to (build, desktop, launch) from README.md."""
    rows = {identity: (build, desktop, launch) for identity, build, desktop, launch
            in REGISTRY_ROW.findall((UAT / "README.md").read_text())}
    if not rows:
        raise ValueError("No backends found in docs/uat/README.md registry")
    return rows


def applicable(declaration, backends, identity):
    """Resolve a Backends: declaration into a set of registry IDs."""
    text = declaration.strip().rstrip(".").strip()
    if text == "all":
        return set(backends)
    if text.startswith("all except "):
        excluded = {item.strip() for item in text[len("all except "):].split(",")}
        selected = set(backends) - excluded
    else:
        excluded = {item.strip() for item in text.split(",")}
        selected = excluded
    unknown = excluded - set(backends)
    if unknown:
        raise ValueError(f"{identity}: unknown backends {sorted(unknown)}")
    if not selected:
        raise ValueError(f"{identity}: applies to no backend")
    return selected


def catalogue(backends):
    """Load scenarios, validating identity, applicability and structure."""
    found = []
    ids = set()
    for path in sorted(UAT.glob("*.md")):
        text = path.read_text()
        matches = list(SCENARIO.finditer(text))
        for index, match in enumerate(matches):
            identity, area, title = match.groups()
            if identity in ids:
                raise ValueError(f"Duplicate UAT scenario: {identity}")
            ids.add(identity)
            end = matches[index + 1].start() if index + 1 < len(matches) else len(text)
            body = text[match.end():end]
            declared = re.search(r"^Backends: (.+)$", body, re.M)
            if not declared:
                raise ValueError(f"{identity}: missing Backends: line")
            for part in ("Steps:", "Expected:"):
                if part not in body:
                    raise ValueError(f"{identity}: missing {part}")
            found.append((identity, area, title, path.relative_to(ROOT),
                          applicable(declared.group(1), backends, identity)))
    if not found:
        raise ValueError("No UAT scenarios found")
    return found


def main():
    """Write fresh NOT RUN records without changing acceptance evidence."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true",
                        help="validate the registry and every scenario")
    parser.add_argument("--list", action="store_true",
                        help="print applicable scenario counts per backend")
    parser.add_argument("--backend", help="registry ID of the backend under test")
    parser.add_argument("--area", action="append", default=[],
                        help="restrict the checklist to an area such as TBL")
    args = parser.parse_args()
    backends = registry()
    cases = catalogue(backends)
    if args.check:
        print(f"Validated {len(cases)} unique UAT scenarios for {len(backends)} backends")
        return
    if args.list:
        for backend in backends:
            count = sum(backend in targets for *_, targets in cases)
            print(f"{backend}: {count} scenarios")
        return
    if args.backend not in backends:
        parser.error("--backend requires one of: " + ", ".join(backends))
    areas = {area.upper() for area in args.area}
    selected = [case for case in cases if args.backend in case[4]
                and (not areas or case[1] in areas)]
    if not selected:
        parser.error("no scenarios match the requested backend and areas")
    revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    dirty = bool(subprocess.check_output(["git", "status", "--porcelain"], cwd=ROOT, text=True))
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    directory = ROOT / "build/uat" / f"{stamp}-{args.backend}"
    directory.mkdir(parents=True)
    build, desktop, launch = backends[args.backend]
    lines = [f"# UAT run: {args.backend}", "", f"Revision: `{revision}`; dirty: {dirty}.",
             f"Build: {build}. Desktop: {desktop}. Launch: {launch}.", "",
             "Tester: TODO; OS/desktop version: TODO; theme/scaling: TODO.",
             "Build and automated checks: TODO. Manual execution: NOT RUN.", "",
             f"Scenarios: {len(selected)}.", ""]
    for identity, _, title, source, _ in selected:
        lines.extend([f"## {identity} — {title}", "", f"Scenario: `{source}`.",
                      "Result: NOT RUN. Observations/evidence: TODO.", ""])
    report = directory / "results.md"
    report.write_text("\n".join(lines))
    print(report.relative_to(ROOT))


if __name__ == "__main__":
    main()
