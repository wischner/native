# Canvases and pointer input

Covers Architecture Sections 18 and 19 (panels and paintable canvases) and
the pointer contract of Section 5. Prerequisites: `vision --new-features`,
`vision --uat-workbench` and `vision --mouse-shaders`.

### UAT-SURF-001 — Canvas text input and composition

Backends: all.

Steps: in the feature acceptance window type plain text, accented letters and,
where the desktop offers an input method, composed text (dead keys or an IME).
Press Escape. Switch to another application while typing and come back.

Expected: the Input line shows exactly the committed UTF-8 text; dead keys
and composition do not insert intermediate characters. Escape clears it.
GEM reports "ASCII keyboard text" in the profile line and accepts ASCII only.

### UAT-SURF-002 — Click counts and modifiers

Backends: all.

Steps: click, double-click and triple-click the canvas; Shift-click,
Ctrl-click and Alt-click it; use the right and middle buttons.

Expected: the status bar reports the click count (1, 2, 3) and the modifier
mask for each press. Double clicks are recognised with the desktop's own
double-click time where it exposes one.

### UAT-SURF-003 — Drag pointer capture

Backends: all.

Steps: in the workbench read the "Drag capture" capability. Press in the
capture area, drag outside the window, move around, and release outside.
Repeat while another window overlaps the workbench.

Expected: the capability reads "supported" everywhere except GEM. The press
acquires the lease ("Drag capture active"); pointer coordinates keep updating
outside the area and the window until release, and "Released at" names the
outside position. GTK Wayland/elementary, macOS and Haiku grant the lease
only while the button is held, which the press always satisfies. GEM reports
"Not captured" with the AES reason and still ends the gesture without a stuck
grab. Releasing always ends the drag; a system takeover reports cancellation.

### UAT-SURF-004 — Relative capture and hover hiding

Backends: all.

Steps: in `vision --mouse-shaders` click the image, choose **Pointer → Capture
relative motion**, move the mouse, then press Escape. Choose **Pointer →
Toggle hover hiding** and move over the image and over the editor.

Expected: where relative capture is supported (SDL2) the title reports dx/dy
while the cursor stays confined, and Escape releases it. Other backends refuse
the request with a reason and leave the pointer free. With hover hiding the
cursor disappears only over the image child and reappears over the editor
and menus.

### UAT-SURF-005 — Canvas scrolling and scrollbar policy

Backends: all.

Steps: open the Code editor and the Collection controls; shrink them until
content overflows; scroll with the wheel, arrows, troughs and thumbs. Repeat
in an OPEN LOOK and Motif session with the native scrollbars.

Expected: scrollbars appear only when content overflows (automatic policy),
reach both exact ends, and repaint the content without tearing. Scrollbars
use the native widget where the backend provides one.
