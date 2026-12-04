# User acceptance testing (UAT)

UAT is the final acceptance phase after build and automated regression checks.
Run it on the actual backend desktop with Vision, using the same revision and
assets as the build under review. A passing build, synthetic signal, or
headless test does not mark a visual or interactive UAT scenario passed.

The catalogue covers the whole public library: every Architecture section and
every public control has at least one scenario, and every scenario names the
backends it applies to. Run every applicable scenario for each backend.

## Backend registry

The checklist script accepts exactly these identifiers. Each row names the
build, the desktop that qualifies the run, and how to launch Vision there.
Window managers are not interchangeable with toolkit names: a Motif build on
TWM, or a GTK build on a non-Wayland session, is not an acceptance run.

| ID | Build | Acceptance desktop | Launch |
| --- | --- | --- | --- |
| `wayland` | `docker-wayland` | GTK 4 on a Wayland compositor | F5 **Linux GTK4, Wayland** |
| `elementary` | `docker-elementary` | Pantheon on the `echo` VM | F5 **Elementary OS, VM** |
| `x11` | `docker-x11` | Monochrome Xephyr with TWM | F5 **Linux X11, Xephyr** |
| `sdl2` | `docker-sdl2` | Host desktop through SDL2 | F5 **Linux SDL2, local** |
| `openmotif` | `docker-openmotif` | CDE/dtwm in Xephyr | F5 **Linux Motif/CDE, Xephyr** or `scripts/linux/toolkit-session-run.sh openmotif` |
| `openlook` | `docker-openlook` | olwm in Xephyr | F5 **Linux OPEN LOOK, Xephyr** or `toolkit-session-run.sh openlook` |
| `wmaker` | `docker-wmaker` | Window Maker in Xephyr | F5 **Linux Window Maker, Xephyr** or `toolkit-session-run.sh wmaker` |
| `gemix` | `docker-gemix` | GEM desktop, direct transport, Rasta viewer | F5 **GEM, Rasta@SDL2** |
| `gemix-gemd` | `docker-gemix-gemd` | GEM desktop through `gemd` | `scripts/gemix/gemd-session.sh` |
| `windows` | `docker-win` | Windows 11 desktop on `whiskey` | F5 **Windows 11, VM** |
| `haiku` | `docker-haiku` | Haiku desktop on `hotel` | F5 **Haiku, VM** |
| `macos` | `scripts/macos/remote/build.sh` | macOS desktop on `mike` | F5 **macOS, VM** |

## Scenario catalogue

| Area | Scenarios | Entry point |
| --- | --- | --- |
| [Application, windows and menus](APPLICATION.md) | UAT-APP-001 to 010 | `vision`, `vision --uat-workbench` |
| [Basic controls and keyboard](CONTROLS.md) | UAT-CTL-001 to 008 | `vision`, **Window → Edit form and tab order** |
| [Layout managers](LAYOUT.md) | UAT-LAY-001 to 003 | **Window → Layout managers** |
| [Graphics, images, fonts and themes](GRAPHICS.md) | UAT-GFX-001 to 007 | `vision`, `vision --uat-workbench`, `vision --new-features` |
| [Clipboard](CLIPBOARD.md) | UAT-CLIP-001 to 004 | `vision`, **Window → Code editor** |
| [Collections and trees](COLLECTIONS.md) | UAT-COL-001 to 005 | **Window → Collection controls**, `vision --collections` |
| [Tables and column headers](TABLES.md) | UAT-TBL-001 to 008 | `vision --uat-tables` |
| [Source editing](CODE-EDIT.md) | UAT-CODE-001 to 004 | **Window → Code editor** |
| [Split views and tabs](SPLIT-TABS.md) | UAT-SPLIT-001 to 004 | `vision --split-view`, `vision --input-chrome`, `vision --uat-workbench` |
| [Input controls and window chrome](INPUT-CHROME.md) | UAT-CHROME-001 to 006 | `vision --input-chrome`, `vision --new-features` |
| [Files and folders](FILE-DIALOGS.md) | UAT-FILE-001 to 006 | `vision --uat-files <directory>` |
| [Settings and date/time pickers](SETTINGS-PICKERS.md) | UAT-SET-001 to 004 | `vision --settings`, `vision --edit-form` |
| [Property grids and toolbars](PROPERTIES-TOOLBARS.md) | UAT-PROP-001 to 004 | `vision --properties` |
| [Canvases and pointer input](SURFACES.md) | UAT-SURF-001 to 005 | `vision --new-features`, `vision --uat-workbench`, `vision --mouse-shaders` |
| [Background work, audio and processes](SERVICES.md) | UAT-SVC-001 to 005 | `vision --infinity-test` |
| [Image shaders and the CRT terminal](SHADERS.md) | UAT-SHD-001 to 004 | `vision --mouse-shaders`, `vision --retro-terminal` |
| [Configuration, resources and screens](PERSISTENCE.md) | UAT-CFG-001 to 004 | `vision --uat-workbench`, `vision --new-features` |

Each scenario has a stable `UAT-AREA-NNN` ID, a `Backends:` line, steps and
observable expected results. `Backends:` is `all`, `all except <ids>` or a
comma-separated list of registry IDs. Where behavior legitimately differs by
backend (for example multiple file selection), the scenario applies to all
backends and its expected result names the difference. Keep IDs when refining
steps; add a new ID for a new behavior. Link a discovered bug to its scenario
and backend in [the issue register](ISSUES.md). Preserve original observations
even when implementation changes.

## Run the phase

1. Build using the documented backend target and run relevant automated checks.
2. Prepare a checklist with `python3 scripts/uat/run.py --backend x11`.
   The script records the revision, dirty state, the backend's desktop and
   launch instructions, and every applicable scenario under `build/uat/`.
   Use `--area TBL` (repeatable) to restrict it to areas. It never runs Vision
   or marks a test passed. `--check` validates scenario IDs, `Backends:` lines
   and the presence of steps and expected results; `--list` prints the
   applicable scenario count for every backend.
3. Launch the selected backend's Vision on its matching desktop using the
   entry point the scenario names. Keep `retro-terminal/` beside Vision.
4. Record each result as **PASS**, **FAIL**, **BLOCKED**, or **NOT RUN**, with
   observations and screenshot/log paths. For paired tables, both must pass.
   Record toolkit/OS, theme, scaling, build identity and tester.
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

The [implementation checks](runs/2026-11-28-implementation.md) and the
[file-dialog audit](runs/2026-11-28-file-dialogs.md) record build and
automated evidence gathered before manual UAT. They are not UAT passes.

The [2026-12-04 report](runs/2026-12-04-reported.md) records two later user
findings. The OPEN LOOK window Quit failure is still open; it has been
reproduced on the Settings window. The macOS three-button freeze is fixed and
awaits UAT.
