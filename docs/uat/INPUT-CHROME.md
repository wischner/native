# Input controls and window chrome

Covers Architecture Section 17 controls not covered by their own areas:
combo boxes, list boxes, directory and message dialogs, rulers, status bars
and hosted toolbar controls. Prerequisites: `vision --input-chrome`, and
`vision --new-features` with `retro-terminal/` beside Vision.

### UAT-CHROME-001 — Selection and editable combo boxes

Backends: all.

Steps: open the selection-only combo and choose each entry by mouse; then use
the keyboard to change it while closed and while open. In the editable combo
type `30 mm`, choose a list item, and type again.

Expected: popups open below (or where the desktop places them), match the
field width and close on selection, Escape or an outside click. The
selection-only combo never accepts typed text; the editable one keeps typed
text and replaces it on list selection.

### UAT-CHROME-002 — List box

Backends: all.

Steps: select rows One to Five by mouse, keyboard and wheel scrolling. Resize
the window so the list scrolls.

Expected: native list presentation, single selection, and correct row
reported after every change.

### UAT-CHROME-003 — Directory dialog

Backends: all.

Steps: press **Select folder…**, choose a folder, then reopen and cancel.

Expected: a native folder panel opens owned by the window. Acceptance reports
the folder path; cancellation reports "Folder selection cancelled".

### UAT-CHROME-004 — Message box

Backends: all.

Steps: press **Three-button message…** and answer by clicking each button
in turn: Yes, No and Cancel. Open it again and answer with the keyboard
(Return for the default button, Escape), then with the frame close where
available. While an alert is open, move and use another Vision window.

Expected: the desktop's standard alert, with its icon and three buttons,
blocks only its owner. Every click and key reaches the alert at once; the
program never freezes with the alert on screen (on macOS it is a sheet on the
owner). The window reports Yes/No/Cancel style results as chosen and the
cancellation result for Escape or close. Other windows stay responsive.

### UAT-CHROME-005 — Rulers and status bar

Backends: all.

Steps: move the pointer over the client area and watch both rulers. Resize
the window. Read the two status parts.

Expected: rulers occupy the top and left edges with minor ticks every 10 and
majors every 50 units and track the pointer. The status bar shows "Ready" and
the tick description in separate parts. Client content never paints under the
non-client strips.

### UAT-CHROME-006 — Ruler markers and hosted toolbar controls

Backends: all.

Steps: in `vision --new-features` drag both ruler triangles and the tab
marker; try dragging the fixed block. Use the hosted combo in the toolbar,
then **Test → Toggle hosted controls** twice, and **Test → Focus canvas**.

Expected: movable markers snap to 0.1-unit steps inside the active range and
report "dragging" then "released"; the block does not move. The hosted combo
works, disappears with the toggle and returns with its previous selection.
The icon tool is square. Focus returns to the canvas from the menu.
