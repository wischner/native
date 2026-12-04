# Tables and column headers

Prerequisites: open `vision --uat-tables` on the backend desktop. The top table
has 120 materialized rows in Documents and Images groups. The bottom table has
1,000,000 virtual rows. Both have Name, Type, Modified and Size columns.
Run every header action in both tables (eight headers in total). Record theme,
scaling and the exact backend in the run report.

### UAT-TBL-001 — Open and inspect both tables

Backends: all.

Steps: open Vision Table View. Inspect every heading, text/icon alignment,
borders, group bands, vertical/horizontal scrollbar ends and empty areas.
Resize the window larger and smaller; toggle alternating rows and grid lines.

Expected: headings and native controls remain legible, complete and aligned.
Both data modes use the backend's consistent scrollbar style and placement;
no blue fallback slider or clipped arrows appear. Empty areas are painted.

### UAT-TBL-002 — Sort all eight headers in both directions

Backends: all.

Steps: click each of the four headers in the top table twice, then repeat for
the bottom table. Scroll after each sort. Switch between different headers.

Expected: first click selects ascending order, second descending. Only the
active column shows a complete correctly oriented sort indicator. Name/Size
use numeric order, Modified chronological/day order. Type orders the top
Document/Image groups and the bottom Generated/On demand buckets. Other sorts
order rows inside each top group. Equal keys retain deterministic ID order.
Sorting one table does not sort the other. A native indicator is used where
available; a fallback matches the tree disclosure triangle style.

### UAT-TBL-003 — Resize all eight columns

Backends: all.

Steps: drag every header divider left and right in both tables. Include narrow
widths, a rapid reversal, a release outside the table and a stationary click.
Repeat with the pointer on both sides of the divider and then over the header's
center. On Mac, include starts seven points to either side, then the quiet
margin ten points away. Release over the body, move across cells and empty
stripes, leave/re-enter the table, and repeat after switching windows. On
Haiku, watch group labels continuously during slow drags and rapid reversals;
checking only the final frame is insufficient.

Expected: dividers resize their columns within limits; header text and cells
remain aligned. A resize neither sorts nor reorders. Release restores the
ordinary pointer outside the divider. A stationary click does not jump widths.
The trailing column may fill spare viewport space.

### UAT-TBL-004 — Expand and collapse both groups

Backends: all.

Steps: independently collapse/expand Documents and Images, then collapse both.
Repeat after each sort direction and after resizing columns. Re-expand both.

Expected: equal-height adjacent collapsed bands with no extra blank section
spacing, one title and disclosure per group,
correct member rows, no duplicated labels, white rectangles or stale content.
The virtual table is ungrouped; group disclosure is not applicable to it.

### UAT-TBL-005 — Cross the horizontal viewport boundary

Backends: all.

Steps: in both tables, resize columns until their total width is narrower than,
equal to, and wider than the viewport. Scroll horizontally to both ends while
wide; shrink columns while scrolled right. Resize the window through the same
boundaries. Repeat with a vertical scrollbar present and groups collapsed.

Expected: horizontal scrolling appears only when needed, covers the full range,
clamps after shrink, and hides again without a gap. Header and row offsets
match. Scrollbars retain native style, bounds and correct thumb proportions.

### UAT-TBL-006 — Reorder columns

Backends: all.

Steps: drag each header's center before/after another column in both tables.
Try moving the first column to the last and back; then sort and resize it.
On Mac, repeat just outside the resize zone; this margin must not reorder.

Expected: a deliberate drag reorders complete columns without changing cell
identity, sorting, or resizing them. A divider drag always resizes. Name's
sort indicator still works after moving it. A short click still sorts once.

### UAT-TBL-007 — Preserve identity and search after sorting

Backends: all.

Steps: select rows, sort each column, and inspect the selection. Search for
Item 78 in the top table. Use **Scroll to row 900,001** in the virtual table
before and after each sort direction. Scroll to the final row.

Expected: surviving selections refer to the same record IDs, searches reveal
the requested record in its new position, and the last row is reachable.
The virtual table remains responsive without creating a million row widgets.

### UAT-TBL-008 — Close, repaint and reopen

Backends: all.

Steps: resize/sort/scroll the tables, then quit the Table View using the window
manager. Move, resize and interact with the main Vision window. Reopen Table
View. Repeat while another modeless feature window is open; finally quit Vision.

Expected: only the requested window closes. Other windows repaint and respond;
no blank windows, stuck pointer/grab, frozen event loop or crash remains.
Reopened tables have valid headers, groups and scrollbars.
