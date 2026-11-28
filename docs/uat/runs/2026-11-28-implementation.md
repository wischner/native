# Table UAT implementation checks — 2026-11-28

Source: working tree based on `009ff38`, including uncommitted header/UAT fixes.
These are implementation and automated/assisted desktop checks. They do not
mark the user's manual UAT catalogue passed. Windows and Haiku native desktop
acceptance, and the complete manual checklist on every backend, remain pending.

## Builds

The eleven documented Docker targets build: X11, SDL2, OPEN LOOK, Window Maker,
Motif, GTK Wayland, Elementary, Windows, Haiku, direct GEM and libgem/gemd.
`build/uat-final-builds.log` records the final incremental sweep.

After explicit user authorization, `scripts/macos/remote/build.sh` synchronized
the working tree to `mike` and built with AppleClang/the Apple SDK.
Logs: `build/uat-macos-build.log`, `build/uat-macos-final-build.log`.
The earlier automatic approval rejection is resolved by that authorization.

## Automated coverage

| Backend | Checks and result | Evidence under `build/` |
| --- | --- | --- |
| Shared models | Every sample sort direction; all million virtual IDs form valid ordered permutations; exact-name search returns the new rank; materialized groups retain membership. PASS. | `uat-*-tests.log` |
| X11 | Model tests and real XTest header resize/navigation regression. PASS. | `uat-x11-tests.log` |
| SDL2 | Models, actual control pointer routing, shared live header/collection regression. PASS. | `uat-sdl-tests.log`, `uat-sdl-viewport-tests.log` |
| GTK Wayland | Models, native adapters, live collection gestures, native arrow pixels in both directions and light/dark themes. PASS under headless Weston. | `uat-wayland-tests.log`, `uat-wayland-pixels-tests.log`, `uat-wayland-viewport-tests.log` |
| Elementary | Models, GTK/Granite adapters, arrow pixels and live collection gestures. PASS under headless Weston; the Elementary VM itself was not exercised. | `uat-elementary-tests.log` |
| Window Maker | Models, repaint and classic control regressions. PASS under Window Maker. | `uat-wmaker-tests.log` |
| Motif | Models PASS. Native peer/table regression PASS under the documented full CDE helper. Classic control assertions pass, but its existing tree path reports 800 leaked bytes in five XCreateGC/XtAllocateGC allocations; the suite is FAIL. No suppression was added. | `uat-motif-tests.log`, `uat-motif-desktop-tests.log` |
| OPEN LOOK | Models, real scrollbar/WM-close test with both tables and native controls, owner repaint, existing native-peer and ownership/close regressions. PASS under olwm. | `uat-openlook-tests.log`, `uat-openlook-final-tests.log` |
| GEM / gemd | Models and real native input regressions. PASS in both transport builds. | `uat-gemix-tests.log`, `uat-gemd-tests.log` |
| macOS | Models and shared live collection regression PASS. Focused AppKit table suite PASS: both sort directions, equal collapsed group heights, near-divider drag without reorder, cursor reset. | `uat-macos-tests.log`, `uat-macos-headers-tests.log` |
| Windows / Haiku | Cross-build only. Native runtime/visual acceptance NOT RUN. | `uat-final-builds.log` |

The full AppKit UI suite stops before its table assertions on an unrelated
picker presentation check: `date light accessory rows=6..16 field height=21`.
The focused `native_mac_table_header_tests` target isolates the changed table
behavior without suppressing or changing that failing check.

The initial minimal dtwm test session also failed menu dimensions/native focus;
using the documented `cde-xephyr` session resolved the peer regression. The
classic-control leak remains recorded. Build and runtime outcomes are distinct.

## Assisted OPEN LOOK desktop check

A driver exercised Vision `--uat-tables` under olwm: all eight header click
pairs, a resize reversal, scrollbar input, WM close, owner exposure/repaint,
reopening through Vision's Tables button, and orderly owner shutdown. The
screenshots show descending data with indicators, intact main-window content
after close, and a populated reopened table. GDB reports normal exit.
Artifacts: `build/uat/openlook-sorted.png`, `openlook-after-close.png`,
`openlook-reopened.png`, `openlook-gdb.log`, and `drive_openlook.py`.

The originally reported blank-window freeze was not reproduced in this final
sequence. An earlier sanitizer signal came from forcibly terminating the test
session; it did not recur with orderly WM shutdown. The implementation removes
an independently identified ordering risk: native panel items now share the
parent frame's posted destruction queue. F5 and old stock CMake caches also
select SDK 2 consistently. User confirmation is still required to close
TBL-011; retain the original failure record.

## Documentation and UAT phase

`python3 scripts/docs/check.py` checks local links and the UAT registry.
`python3 scripts/uat/run.py --check` validates eight stable scenarios.
`python3 scripts/uat/run.py --backend x11` creates a fresh revision-stamped
NOT RUN report. `git diff --check` verifies patch whitespace.
