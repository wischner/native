# Graphics, images, fonts and themes

Covers Architecture Sections 6 (painting), 7 (custom drawing) and 10 (fonts).
Prerequisites: `vision`; prepare a small PNG, a JPEG and a TrueType or
OpenType font file in a writable folder.

### UAT-GFX-001 — Painted primitives and theme samples

Backends: all.

Steps: inspect the main window's painted area: the image frame, theme button,
custom check and radio, themed list and the text lines. Toggle the editing
check box, cover the window with another window and uncover it.

Expected: theme samples match the desktop's real controls in colour, relief
and font. The custom check follows the editing check box. Covered regions
repaint exactly, with clipping intact and no flicker of the whole window.

### UAT-GFX-002 — Open PNG and JPEG images

Backends: all.

Steps: **File → Open image…** and open the PNG, then the JPEG. Try a file that
is not an image. Choose **Demo → Reset image**.

Expected: the image appears clipped to the 180x120 frame and the status line
reports its dimensions. An unreadable file reports an error and keeps the
previous image. Reset restores the generated image.

### UAT-GFX-003 — Save PNG and JPEG images

Backends: all.

Steps: **File → Save image…**; save as `vision` (no extension), as
`copy.jpg`, and over an existing file, first declining then accepting the
replacement. Open each saved file in another application.

Expected: the missing extension becomes `.png`; JPEG is chosen by its
extension. Overwrite confirmation follows UAT-FILE-005. Saved files open
elsewhere with the same visible content.

### UAT-GFX-004 — Installed, file and memory fonts

Backends: all.

Steps: read the "Installed fonts" line and the two TTF samples. Choose
**Demo → Load first installed font**, then **File → Load TTF/OTF…** and pick
the prepared font. Start `vision --new-features` and compare the 24-pixel
line-height and em samples.

Expected: the installed-font count is non-zero where the system has fonts.
File and memory samples render with the chosen face; the font/gpx widths
agree. The em sample is at least as large as the line-height sample. SDL2
without SDL2_ttf uses its bitmap stock font but still renders portable fonts.

### UAT-GFX-005 — Standard command icons

Backends: all.

Steps: in `vision --uat-workbench` inspect the twelve standard icons.

Expected: every command is named. Its icon either shows the desktop's own
artwork or a clear outline box marked "(none)" where the backend has no stock
image for that command. Present icons are crisp at 24 pixels and match their
names.

### UAT-GFX-006 — Resize and dither filters

Backends: all.

Steps: in the workbench, compare the original gradient with the nearest,
linear and dithered copies.

Expected: nearest scaling shows hard 3x3 blocks; linear shows smooth
gradients; the dithered copy uses only black and white dots that preserve the
gradient's brightness. Diagonals remain visible in all four.

### UAT-GFX-007 — Monochrome and colour composition

Backends: x11, gemix, gemix-gemd.

Steps: run Vision on the monochrome desktop (TWM in monochrome Xephyr, or the
GEM viewer). Open an image, the Collection controls and the workbench.

Expected: monochrome windows keep crisp black ink on white paper. Colour
images are presented through the colour overlay on GEM (or dithered on
1-bit X visuals) with correct clipping, paint order and occlusion by other
windows. No overlay remains after its window closes.
