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
| COL-001 | UAT-COL-005, UAT-APP-010, UAT-SET-003 | OPEN LOOK | olwm Quit removed controls but left an empty frame. Reported on Collections and reproduced on Settings and Pickers, including calendar open/close followed by time stepping. Frame teardown now detaches XView’s shared focus indicator before destroying children; combo items release their attached menus without a second destruction. Settings and picker session regressions require complete closure, a surviving owner and no stale-resource warnings; the Settings test is no longer an expected failure. See the [fix report](runs/2026-12-07-pickers-close.md). | Awaiting UAT |
| CHROME-001 | UAT-CHROME-004 | Macintosh | The three-button message froze the program: the synchronous sheet wait ran the run loop without dispatching AppKit events, so clicks and keys never reached the alert. It now dequeues and sends events while waiting. `native_mac_runtime_tests` answers the alert with real clicks. | Awaiting UAT |

## Reported 2026-12-07

| Issue | Scenario | Backends | Defect and implementation | Acceptance |
| --- | --- | --- | --- | --- |
| SET-001 | UAT-SET-003, UAT-SET-004 | OPEN LOOK | User reports focus arrows on both time-step buttons and unequal arrow sizes. Internal raw XView buttons bypassed the ordinary button tab-order binding; they now explicitly disable keyboard acceptance. The captured fixture shows equal mirrored step glyphs; native pixel regression covers both glyphs across sizing and seconds changes. | Awaiting UAT |
| CTL-001 | UAT-CTL-006, UAT-SET-004 | OPEN LOOK | Vision edit form did not cycle through its tab order. Editable combos targeted their menu arrow, picker inner combos were rejected at zero order, and companion text items lacked shared keyboard routing. The adapter now focuses native text and routes traversal through the owning combo/picker, preserving zero-order inner fields and mouse-only arrows. `native_openlook_form_tests` exercises the actual Vision form with XTest input. | Awaiting UAT |

## File and folder audit

The [file-dialog audit](runs/2026-11-28-file-dialogs.md) records implementation
coverage and verification for [UAT-FILE scenarios](FILE-DIALOGS.md). Compound
mask normalization, Motif/WINGs/GEM filtering, Mac type choices, completed-name
overwrite checks and XView narrow-field layout have fixes awaiting manual UAT.
