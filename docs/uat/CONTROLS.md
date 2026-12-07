# Basic controls and keyboard

Covers Architecture Sections 3 (signals), 4 (properties) and 12 (text
editing) for buttons, checks, radios, lists, text editors, password entry and
keyboard traversal. Prerequisites: `vision` main window unless noted.

### UAT-CTL-001 — Push buttons

Backends: all.

Steps: on OPEN LOOK, check that the action button caption is centered
horizontally and vertically inside its native rounded face, including after
resizing. Click the main window's action button several times. Press and hold it,
move off before releasing, and release. Give it keyboard focus with Tab and
activate it with Space and with Enter.

Expected: each completed click or keyboard activation increments "Native
button activations" exactly once. Releasing outside the button does not
activate it. Pressed, hot and focused states use the native look.

### UAT-CTL-002 — Check boxes and radio buttons

Backends: all.

Steps: toggle the editing check box with the mouse and with Space. Select the
Compact and Detailed radio buttons alternately with the mouse and keyboard.

Expected: the check box toggles the editors between editable and read-only
and the status line reports the state. Exactly one radio button is selected;
the status line names the selection. Programmatic startup state is shown
before any interaction.

### UAT-CTL-003 — Text list selection

Backends: all.

Steps: click each row of the feature list; move the selection with the arrow
keys, Home and End. Resize the window so the list must scroll, then scroll it.

Expected: one row is selected at a time and the status line repeats its text.
Keyboard movement and scrolling follow the native list behavior.

### UAT-CTL-004 — Single-line validation and multiline editing

Backends: all.

Steps: type into the single-line editor until it holds 36 bytes, then type
more, paste a long string, and try a Tab character. Type accented text (for
example `čšž`). In the multiline editor type several lines, select with
Shift+arrows and the mouse, undo where the toolkit offers it, and delete.
Disable editing with the check box and try typing again.

Expected: the single-line editor rejects changes beyond 36 bytes or containing
a tab, keeping the previous text. The status line reports the UTF-8 byte
count after each accepted change. Multiline text wraps or scrolls natively.
Read-only editors still allow selection and copying but refuse changes.
GEM physical text input is ASCII-only (`app::get_unicode_text_input_supported`).

### UAT-CTL-005 — Password entry

Backends: all.

Steps: start `vision --uat-workbench`. Type a password, including spaces and
an accented letter, into the masked field. Use Backspace, then copy (Ctrl+C)
and try pasting the result into another application.

Expected: only masking glyphs are shown and the status bar reports the
character count, never the text. Backspace removes one character. Copying
from the field does not expose the password to the clipboard.

### UAT-CTL-006 — Edit form traversal

Backends: all.

Steps: open **Window → Edit form and tab order**. Press Tab from the first
field through all fields, then Shift+Tab back. Enable "Include optional
field" and repeat. Press Enter in the single-line fields, in "Enter-as-Tab
OFF", and in Notes. Click "Skipped (no tab order)", edit it, then press Tab.

Expected: focus follows the numbered order 1 to 12 and wraps at both ends;
the optional field joins at 4 only when enabled. Enter moves to the next field
by default, Shift+Enter moves back, the Enter-as-Tab OFF field keeps focus,
and Notes inserts a new line. The unordered field accepts clicks and editing
but is never reached by Tab. City, Date and Time focus their editable text,
without stopping on a menu arrow or time-step button. From Close, Tab wraps
to First name; from First name, Shift+Tab wraps to Close. Repeat both full
circuits to check focus after returning from the multiline and picker fields.
Reset restores every field.

### UAT-CTL-007 — Derived theme-painted control

Backends: all.

Steps: in `vision --uat-workbench`, Tab to the custom control below the
password field. Press Space and Enter; click it. Tab away and back.

Expected: it shows a native-looking button face with the desktop's focus
indicator only while focused. Each activation toggles the label between on
and off and the status bar reports the change.

### UAT-CTL-008 — Disabled and read-only presentation

Backends: all.

Steps: clear the editing check box in the main window. Open **Window →
Properties and toolbars** and inspect disabled toolbar items. Open the edit
form and clear "Include optional field".

Expected: read-only editors and disabled items use the desktop's disabled
look, refuse input and are skipped by keyboard traversal where the contract
says so. Re-enabling restores their normal look and behavior immediately.
