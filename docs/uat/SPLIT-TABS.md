# Split views and tabs

Covers Architecture Section 16: `split_view`, `tab_view` and `tab_strip`.
Prerequisites: `vision --split-view`, `vision --input-chrome` and
`vision --uat-workbench`.

### UAT-SPLIT-001 — Splitter dragging and minimums

Backends: all.

Steps: in Vision Split View drag the splitter slowly and quickly to both
extremes, release outside the window, and double-check the title percentages.
Select different rows in both lists after each drag.

Expected: the splitter uses the desktop's sash or grip. Panes never shrink
below 140 and 220 pixels; the title reports the final user ratio.
Programmatic changes do not alter the title. Lists stay responsive.

### UAT-SPLIT-002 — Split view resizing

Backends: all.

Steps: resize the Split View window larger and smaller, including below the
sum of the minimums, then restore it.

Expected: the ratio is preserved where the minimums allow; both panes repaint
fully and the splitter stays reachable. No pane overlaps the other.

### UAT-SPLIT-003 — Tab views on all four edges

Backends: all.

Steps: in Input and Window Chrome switch tabs on the top, bottom, left and
right tab views by mouse and keyboard. Read the page text after each switch.

Expected: each tab view shows its pages with labels on the correct edge;
side tabs use rotated labels in the documented direction. The selected tab
joins its page; content follows the strip. Only user changes emit the
change signal; the borrowed and silent pages keep their content.

### UAT-SPLIT-004 — Non-client tab strip

Backends: all.

Steps: in the workbench click sheet tabs along the bottom strip, including
ones beyond the visible width (resize the window narrower first) and the
selected tab again. Resize back.

Expected: the strip sits at the bottom edge above or below the status bar
without overlap, paints in the menu/theme colours, and reports selection
("Tab strip selected Sheet N") or re-activation of the selected sheet.
Tabs beyond the window are reachable by scrolling the first visible tab.
