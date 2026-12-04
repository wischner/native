# Layout managers

Covers Architecture Section 5 layout contracts: `grid_layout_manager`,
nested grids and `absolute_layout_manager`. Prerequisites: open
**Window → Layout managers** from `vision`.

### UAT-LAY-001 — Grid tracks follow resizing

Backends: all.

Steps: inspect the toggle row, sidebar, four nested cells and status button.
Resize the window wider, narrower, taller and shorter, including very small.

Expected: the fixed 52-pixel rows keep their height; only the content row
grows. The sidebar column keeps a 1:2 ratio with the content column. Cells
keep their 6-pixel margins; no control overlaps another or the frame.

### UAT-LAY-002 — Nested grid ownership

Backends: all.

Steps: resize as in UAT-LAY-001 and watch the four "Cell" buttons. Click each
cell and the sidebar.

Expected: the 2x2 cells divide only the content cell, each receiving an equal
share. They are placed once, by the nested grid; no cell flickers between two
positions. All buttons remain clickable after every resize.

### UAT-LAY-003 — Switch between grid and absolute layout

Backends: all.

Steps: press **Switch to absolute layout**, resize the window, then press
**Switch to grid layout** and resize again. Repeat twice.

Expected: absolute layout keeps the explicit positions computed at the switch,
whatever the window size. Switching back re-adopts every child into the grid
and resizing applies the grid again. The button text always names the other
layout. No child is lost, duplicated or left at a stale position.
