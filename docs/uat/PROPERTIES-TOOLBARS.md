# Property grids and toolbars

Covers compact property grids and edge toolbars (Architecture Section 17).
Prerequisites: `vision --properties` (Vision Properties and Toolbars).

### UAT-PROP-001 — Editing each property kind

Backends: all.

Steps: edit Name (text), Width (number, including invalid text), Snap to grid
(boolean), Tool and Icon size (choices), and the four border booleans. Use the
keyboard to move between rows and the mouse to start editing.

Expected: each row uses a compact native editor of the right kind. Name
updates the preview border text; Width resizes it; invalid numbers are
rejected without losing the previous value. Border toggles show or hide each
preview edge immediately.

### UAT-PROP-002 — Custom drop-down editor

Backends: all.

Steps: open the Custom canvas row, click each colour swatch, then reopen and
dismiss it with Escape and an outside click.

Expected: the drop-down shows the six swatches, commits the clicked colour,
displays it as `#rrggbb` and reports it in the status bar. Dismissal leaves
the value unchanged and focus returns to the grid.

### UAT-PROP-003 — Toolbars on all four edges

Backends: all.

Steps: use the top, second, left, right and bottom toolbars: buttons, the
Snap and Guides toggles, the exclusive Select/Draw tools, Reset borders and
Details. Hover each item.

Expected: toolbars sit on their edges with menu-themed backgrounds and native
or theme tooltips/hover. Toggles show checked state; exclusive tools keep
exactly one selected. Snap and Tool stay synchronized with the property grid.
Reset borders turns all four border properties back on.

### UAT-PROP-004 — Icon size changes

Backends: all.

Steps: change Icon size through 16, 24 and 32 pixels and back.

Expected: tool icons resize, toolbars change thickness without overlapping
the grid or each other, and disabled icons remain recognisably disabled.
