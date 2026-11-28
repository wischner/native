# User acceptance testing (UAT)

UAT is the final acceptance phase after build and automated regression checks.
Run it on the actual backend desktop with Vision, using the same revision and
assets as the build under review. A passing build, synthetic signal, or
headless test does not mark a visual or interactive UAT scenario passed.

## Scenario catalogue

| Area | Scenarios | Entry point |
| --- | --- | --- |
| [Files and folders](FILE-DIALOGS.md) | UAT-FILE-001 through UAT-FILE-006 | `vision --uat-files <directory>` |
| [Tables and column headers](TABLES.md) | UAT-TBL-001 through UAT-TBL-008 | `vision --uat-tables` |

Add future areas as separate Markdown files here. Each scenario has a stable
`UAT-AREA-NNN` ID, prerequisites, steps and observable expected results.
Keep IDs when refining steps; add a new ID for a new behavior. Link a discovered
bug to its scenario and backend in [the issue register](ISSUES.md). Preserve
original observations even when implementation changes.

## Run the phase

1. Build using the documented backend target and run relevant automated checks.
2. Prepare a checklist with `python3 scripts/uat/run.py --backend x11`.
   The script records the revision, dirty state and scenarios under `build/uat/`.
   It never runs Vision or marks a test passed. `--check` validates scenario IDs.
3. Launch the selected backend's Vision on its matching desktop. For tables,
   pass `--uat-tables`, or use **Window → Advanced tables** / **Tables…**.
4. Record each result as **PASS**, **FAIL**, **BLOCKED**, or **NOT RUN**, with
   observations and screenshot/log paths. For paired tables, both must pass.
   Record toolkit/OS, theme, scaling, build identity and tester; window managers
   are not interchangeable with toolkit names.
5. Link failures to the issue register. Add a focused automated regression when
   possible, repair the implementation, then rerun the affected scenario and
   neighboring interactions. A code fix remains **awaiting UAT** until exercised.
6. Copy the reviewed report into `docs/uat/runs/` with a date and backend in its
   filename, retaining previous runs. Link it from the issue register and the
   feature matrix. Keep transient captures and binaries in `build/uat/`.

Acceptance requires all applicable scenarios passed. Untested or blocked
scenarios are an explicit limitation, not a pass. Remote transfers/deployment
still follow the session's permissions and existing backend scripts.

The [initial table report](runs/2026-11-28-reported.md) records the user's first
UAT findings. It is not a claim that these issues have been retested.

The [second table retest](runs/2026-11-28-retest.md) records the remaining
Macintosh/Haiku failures and the revised fixes and native regression evidence.
