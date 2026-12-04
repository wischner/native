# Source editing

Covers Architecture Section 14 (`code_edit`). Prerequisites:
**Window → Code editor** from `vision`. The document is a short C++ program
with a breakpoint, a current-line marker and an info diagnostic.

### UAT-CODE-001 — Styles, gutter and markers

Backends: all.

Steps: inspect line numbers, syntax colours (keywords, strings, comments), the
breakpoint and current-line markers and the diagnostic on `message`. Click
the gutter of several lines twice each.

Expected: all four overlays are visible and aligned with their text. Gutter
clicks add and then remove a breakpoint and the status line names the line.

### UAT-CODE-002 — Editing, navigation and selection

Backends: all.

Steps: type new lines, including tabs and accented characters. Navigate with
arrows, Home/End, Page Up/Down and Ctrl+Home/End. Select by dragging and with
Shift+arrows. Use Backspace and Delete across line boundaries.

Expected: the caret and selection track the text exactly; line numbers and
syntax colours update immediately. The status line reports the logical line
count after each change.

### UAT-CODE-003 — Completion popup

Backends: all.

Steps: put the caret inside the program and press **Show completion**. Move
with Up/Down and accept with Enter; repeat and accept with Tab; repeat and
dismiss with Escape and by clicking elsewhere.

Expected: the popup appears at the caret, lists three items with their
details, and inserts exactly the chosen text once. Dismissal inserts nothing
and returns focus to the editor.

### UAT-CODE-004 — Large documents and scrolling

Backends: all.

Steps: paste 2,000 lines of text, scroll with the wheel and scrollbars to the
end and back, and resize the window narrower than the longest line.

Expected: the editor stays responsive; horizontal and vertical scrolling cover
the full document and the gutter stays fixed during horizontal scrolling.
