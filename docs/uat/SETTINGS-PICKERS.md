# Settings and date/time pickers

Covers settings navigation and civil date/time pickers (Architecture
Section 17). Prerequisites: `vision --settings` and `vision --edit-form`.

### UAT-SET-001 — Settings sidebar navigation

Backends: all.

Steps: select General, Dates and Time in the sidebar by mouse and keyboard;
use the sidebar search where the backend presents one. Change a value on each
page, switch pages and come back.

Expected: the sidebar uses the desktop's settings navigation look with the
calendar, clock and gear icons. Page values survive switching. Windows uses a
WinUI NavigationView; elementary uses Granite; other backends use their
native list or classic presentation as recorded in the control audit.

### UAT-SET-002 — Date picker rules

Backends: all.

Steps: on Dates choose several dates through the popup calendar and by typing.
Enable "Exclude Saturdays and Sundays" and "Exclude New Year's Day and
Christmas", choose excluded dates, use **Exclude this date** and **Clear
excluded dates**.

Expected: available dates are accepted and reported; excluded dates are shown
unavailable and rejected with "Unavailable: <date>". Changing rules keeps the
current value and reports whether it is still available.

### UAT-SET-003 — Time picker steps and seconds

Backends: all.

Steps: on Time choose times by typing, by arrows and with any native popup.
Enable fifteen-minute steps, then Show seconds, then try times outside
08:00–18:00. Also open Settings and Pickers afresh, select Dates, open and
close the calendar, switch to Time and press Up. Close the window using the
desktop window menu (olwm **Quit** on OPEN LOOK), then reopen it.

Expected: values snap to the step, seconds appear only when enabled, and
out-of-range times are reported unavailable without corrupting the field.
On OPEN LOOK, the two step glyphs have equal size. Pressing or releasing
either button shows no additional focus arrow and retains the editor caret.
After the calendar/time sequence, closing removes the entire frame, leaves
the main window responsive and allows Settings and Pickers to reopen intact.

### UAT-SET-004 — Pickers inside a form

Backends: all.

Steps: in the edit form Tab into Date (8) and Time (9), change them with the
keyboard only, then Tab onwards.

Expected: keyboard focus enters the picker's editor, Up/Down change the
component under the caret, Enter commits, and Tab continues in order. The
form's feedback line reports the committed date and time.
The OPEN LOOK step buttons are mouse actions, never separate traversal stops.
