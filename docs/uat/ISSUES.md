# UAT issue register

Preserve observations in the [initial report](runs/2026-11-28-reported.md).
“Awaiting UAT” means a code change exists but desktop acceptance has not been
recorded. Automated regression results do not close a visual UAT issue.

| Issue | Scenario | Backends | Defect and implementation | Acceptance |
| --- | --- | --- | --- | --- |
| TBL-001 | UAT-TBL-002, 007 | All | Vision now applies sort requests to grouped materialized rows and a bounded-memory virtual permutation, preserving record IDs. | Awaiting UAT |
| TBL-002 | UAT-TBL-001, 002 | Elementary, GTK4 | Resolve the native sort indicator after GTK layout; give glyphs their theme size. | Awaiting UAT |
| TBL-003 | UAT-TBL-001, 002 | Window Maker, Motif | Use the filled disclosure-style arrow instead of masked pixmaps or tiny beveled button arrows. | Awaiting UAT |
| TBL-004 | UAT-TBL-002 | Windows | Apply sort flags to HDITEM, including Name, separately from LVCOLUMN flags. | Awaiting UAT |
| TBL-005 | UAT-TBL-002 | Haiku | Translate native header clicks into model sort requests and draw the indicator in the native header. | Awaiting UAT |
| TBL-006 | UAT-TBL-001, 005 | Elementary, GTK4 | Use real GTK scrollbars for painted tables and disable overlay scrolling for the native column view. | Awaiting UAT |
| TBL-007 | UAT-TBL-003, 004 | Haiku | Retest failed during dragging. Divider tracking now bypasses native pixel-copy resizing and redraws the title/body from current widths. | Awaiting UAT |
| TBL-008 | UAT-TBL-005 | Haiku | Extend the virtual vertical scrollbar alongside the header, matching native table coverage. | Awaiting UAT |
| TBL-009 | UAT-TBL-004 | Macintosh | Retest showed section gaps despite equal row heights. Use the plain AppKit table style without section padding. | Awaiting UAT |
| TBL-010 | UAT-TBL-003, 006 | Macintosh | Retest failed near dividers and over the body. Widen resize zones, reserve a reorder margin, rebuild cursor rectangles and restore the arrow through document tracking. | Awaiting UAT |
| TBL-011 | UAT-TBL-008 | OPEN LOOK | Closing the table stopped repainting other windows. Native item cleanup now shares the frame's ordered queue; F5/cache SDK selection is aligned. Focused close/repaint and actual Vision close/reopen checks are recorded separately. | Awaiting UAT |
| TBL-012 | UAT-TBL-003, 005, 006 | Shared painted tables | Distinguish click/resize/reorder; clamp scrolling after shrinking columns. | Awaiting UAT |

Verification details and remaining limits are recorded in the
[implementation check report](runs/2026-11-28-implementation.md). Desktop
acceptance remains pending even where an automated interaction passes.

The [second user retest](runs/2026-11-28-retest.md) preserves failures for
TBL-007, TBL-009 and TBL-010; the revised fixes await a new visual retest.

## Reported 2026-12-04

The [2026-12-04 report](runs/2026-12-04-reported.md) preserves both findings
and the reproduction record.

| Issue | Scenario | Backends | Defect and implementation | Acceptance |
| --- | --- | --- | --- | --- |
| COL-001 | UAT-COL-005, UAT-APP-010 | OPEN LOOK | olwm Quit leaves a used window on screen: its controls are removed, but the empty frame and title stay. Reported on the collection window. Reproduced on **Settings and Pickers**: click the empty part of the navigator list, then the page, then Quit. XView warns "Notifier error: Unknown client" and "invalid object (not a pointer), xv_get". A sweep of all eleven Window-menu windows reproduced it only on Settings. Left unfixed by request. `native_openlook_settings_quit_tests` reproduces it and is registered as an expected failure. `native_openlook_session_tests` and `native_owned_close_runtime_tests` guard the other paths. | Open — reproduced |
| CHROME-001 | UAT-CHROME-004 | Macintosh | The three-button message froze the program: the synchronous sheet wait ran the run loop without dispatching AppKit events, so clicks and keys never reached the alert. It now dequeues and sends events while waiting. `native_mac_runtime_tests` answers the alert with real clicks. | Awaiting UAT |

## File and folder audit

The [file-dialog audit](runs/2026-11-28-file-dialogs.md) records implementation
coverage and verification for [UAT-FILE scenarios](FILE-DIALOGS.md). Compound
mask normalization, Motif/WINGs/GEM filtering, Mac type choices, completed-name
overwrite checks and XView narrow-field layout have fixes awaiting manual UAT.
