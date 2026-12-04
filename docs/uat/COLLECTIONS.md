# Collections and trees

Covers Architecture Section 15 and the collection controls `accordion`,
`icon_view` and `tree_view`. Prerequisites: **Window → Collection controls**
from `vision`, or start `vision --collections`. The window holds an accordion of three icon views (Shapes,
Colors, Backgrounds) and a classic tree view.

### UAT-COL-001 — Accordion sections

Backends: all.

Steps: expand Shapes, Colors and Backgrounds in turn by clicking their
headers and by keyboard. Collapse the active section. Resize the window.

Expected: one section is open at a time and the status line names it. Headers
show a disclosure indicator matching the desktop. Content scrolls inside the
open section with the desktop's scrollbar style; outer borders are present.

### UAT-COL-002 — Icon selection and activation

Backends: all.

Steps: in each section click icons, move with the arrow keys, double-click an
icon and press Enter on another. Scroll to the last icon of the 20-item list.

Expected: selection and activation are reported with the correct index.
Icons and labels stay aligned in a grid that reflows with the window width;
selected items use the native selection colour.

### UAT-COL-003 — Tree disclosure, selection and activation

Backends: all.

Steps: in the tree expand and collapse every branch with the mouse and with
the keyboard (Right/Left or + and -). Select items, double-click a leaf, and
collapse a branch containing the selected item.

Expected: expansion state is reported; collapsing an ancestor never leaves a
hidden item selected. Indentation, icons and lines (where the desktop shows
them) are consistent. On Motif the native CDE outline is used.

### UAT-COL-004 — Scrolling and repaint under load

Backends: all.

Steps: shrink the window until both the icon views and the tree must scroll.
Drag thumbs, click arrows and troughs, and use the wheel. Uncover the window
from behind another one.

Expected: scrolling is smooth and complete to both ends; no stale rows,
white rectangles or double-drawn icons appear. Scrollbars keep the desktop's
style and the arrows are not clipped.

### UAT-COL-005 — Window-manager close after use

Backends: all.

Steps: open the collection window and use it: select an icon, expand another
accordion section, select a tree item. Leave it open for at least a minute
while working in the main window. Close it from the desktop's own window
controls: olwm window menu **Quit** on OPEN LOOK, the title-bar close button
on other desktops, the closer on GEM. Repeat once with Vision started under
the F5 debugger, then reopen the window from the main window and close it
again.

Expected: the whole collection window disappears at once — frame, title,
accordion, icon views, tree and check box. No part of it, nor an empty frame,
stays on screen. Vision keeps running, the main window stays responsive and
repaints, the window reopens intact, and Vision later exits normally. Under
the debugger the program is never left stopped by a fault.
