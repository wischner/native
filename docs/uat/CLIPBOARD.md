# Clipboard

Covers Architecture Section 11 and the clipboard commands of Section 12.
Prerequisites: `vision` and one other application on the same desktop that
accepts text and images (a text editor and an image viewer or editor).

### UAT-CLIP-001 — Text copy and paste inside Vision

Backends: all.

Steps: type text in the single-line editor and press the copy button, then
the paste button. Repeat with **Edit → Copy text** and **Edit → Paste text**,
and with Ctrl+C/Ctrl+V inside each editor.

Expected: the multiline editor receives exactly the copied text. The status
line reports success, or a clear rejection when the clipboard is empty.

### UAT-CLIP-002 — Text exchange with other applications

Backends: all.

Steps: copy accented and non-Latin text (for example `Žabe 日本`) from another
application and paste it into Vision. Copy text from Vision and paste it into
the other application. Close Vision after copying and paste again.

Expected: UTF-8 text survives both directions unchanged. GEM exchanges the
ASCII subset only and replaces other characters predictably. Whether
clipboard contents survive Vision exiting follows the desktop's own policy;
record what happened.

### UAT-CLIP-003 — Image exchange with other applications

Backends: all.

Steps: choose **Edit → Copy image** and paste into the image application. Copy
an image there and choose **Edit → Paste image** in Vision.

Expected: the pasted image has the same dimensions and colours. Pasting a
non-image clipboard reports that no image is available. SDL2 without an X11
image format keeps images within the process only; GEM uses its IMG format.

### UAT-CLIP-004 — Editor clipboard commands and undo

Backends: all.

Steps: in **Window → Code editor** select a word and use cut, copy and paste
via keyboard. Paste multi-line text from another application, then undo and
redo the operations.

Expected: cut removes and copies, paste inserts at the caret, and undo/redo
step through the edits in order. Line numbers and styles update immediately.
