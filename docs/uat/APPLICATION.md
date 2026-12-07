# Application, windows and menus

Covers Architecture Sections 5 (windows), 8 (application) and 9 (screens),
plus the main menu model. Prerequisites: start `vision` without arguments
unless a scenario names another entry point. Record the desktop scale factor.

### UAT-APP-001 — Startup and main window presentation

Backends: all.

Steps: start `vision`. Inspect the title, frame, menu bar, client area and
every control row, including the eight feature buttons at the bottom. Note the
initial position relative to the work area and any panel or dock.

Expected: the window opens fully on screen inside the work area, with the
native frame of the desktop. The blue 6-pixel strip starts immediately below
the menu bar; no control is clipped, overlapped or painted over the frame.
Text uses the desktop's control and system fonts. No console error appears.

### UAT-APP-002 — Menu navigation, mnemonics and accelerators

Backends: all.

Steps: open each of File, Edit, Window and Demo with the pointer, then with
the keyboard (Alt or F10 plus the underlined letter where the desktop offers
mnemonics). Move between open menus by hovering. Use Ctrl+O and Ctrl+S and
cancel the dialogs; use Ctrl+A in the multiline editor, then Ctrl+C and
Ctrl+V. Choose **Demo → Reset image**. Dismiss an open menu with Escape and
by clicking outside it.

Expected: menus show the native presentation, separators and the shortcut
text. Each accelerator triggers exactly one command; the status line names
it. Escape and outside clicks close menus without a command. On GEM the
desktop menu bar belongs to the AES and only the application's titles change.

### UAT-APP-003 — Modeless window independence

Backends: all.

Steps: open **Window → Modeless inspector**. Toggle Enabled and Compact mode,
change the list selection and press Apply. Click back into the main window,
type in its editors, then raise the inspector again. Move both windows so
they overlap in both stacking orders. Close the inspector with its frame
button and reopen it.

Expected: both windows accept input at the same time. The inspector is owned
by Vision but is not forced permanently above it. Closing it affects only the
inspector; reopening shows a correctly painted, responsive window.

### UAT-APP-004 — Modal dialog exclusivity and results

Backends: all.

Steps: open **Window → Modal dialog**. Try to click and type in the main
window and the modeless inspector while it is open. Close it with Accept, then
reopen and use Cancel, then reopen and use the frame close button or Escape.

Expected: the owner and its other windows refuse input while the dialog is
open, and the dialog remains reachable above its owner. The status line reports
Accept, Cancel and the cancellation result respectively. The owner regains
focus and input after each close.

### UAT-APP-005 — Move, resize, minimize and restore

Backends: all.

Steps: move the main window partly off screen and back. Resize it larger and
smaller from different edges and corners. Minimize (iconify) and restore it;
maximize and restore where the desktop offers it. Repeat for the Layout
managers window.

Expected: every exposed area repaints without stale pixels or black regions.
Layout-managed children follow the new size; absolutely placed controls keep
their positions. Restoring returns the previous geometry. GEM AES windows
offer the AES full/size controls instead of minimize.

### UAT-APP-006 — Window icon and iconified label

Backends: all.

Steps: inspect the main window's icon in the frame, task switcher, dock or
icon box. Start `vision --uat-workbench`, iconify it and read the icon label.
Press **Toggle icon text**, iconify again, then toggle it back. On GEM open
the desktop window showing the Vision executable instead.

Expected: Vision shows the gear tile icon wherever the desktop displays
window icons. The workbench shows its icon label "UAT bench"; after clearing
it the label follows the window title. Desktops without per-window icons or
labels (for example GEM AES windows) show nothing there; the GEMix desktop
shows `vision.rsc` for the program.

### UAT-APP-007 — Close requests and shutdown

Backends: all.

Steps: with the inspector and Layout managers open, close the main window from
the frame button. Restart Vision, open a modeless window, and choose
**File → Exit**. Restart, open the modal dialog, then try the frame close of
the main window. Repeat once from the terminal-launched session.

Expected: closing the main window ends the process cleanly with all owned
windows. Exit does the same. A close request on a blocked owner does not
bypass the modal dialog. No crash, hang, sanitizer report or orphaned window
remains; the launching terminal or debugger shows a normal exit.

### UAT-APP-008 — Screen geometry

Backends: all.

Steps: start `vision --uat-workbench`. Read the Screens section. Compare each
listed bounds and work area with the desktop's display settings. Where a
second monitor is available, attach it, restart the workbench and repeat.

Expected: one row per attached screen. Exactly one is primary; work areas lie
inside their bounds and exclude panels, docks or menu bars the desktop
reserves. The virtual bounds enclose every screen. Wayland reports monitor
geometry as the work area, as documented.

### UAT-APP-009 — Desktop scaling

Backends: all.

Steps: run Vision at the desktop's normal scale and, where the desktop offers
it, at 150% or 200% (Xft.dpi for X-family and SDL2 sessions). Open the main
window, the Input and window chrome window and a file dialog at each scale.

Expected: geometry, text and pointer hit-testing stay consistent at each
scale; nothing is clipped or blurred beyond the desktop's own scaling. Where
the desktop has no scaling setting, record the fixed scale as the only run.

### UAT-APP-010 — Window-manager close of every window after use

Backends: all.

Steps: open each Vision window from the **Window** menu in turn: Modeless
inspector, Modal dialog, Layout managers, Collection controls, Advanced
tables, Code editor, Split view, Input and window chrome, Properties and
toolbars, Settings and date/time pickers, and Edit form and tab order. In
each one click around: empty areas, lists and navigators, then the content.
Close it from the desktop's own window controls: olwm window menu **Quit** on
OPEN LOOK, the title-bar close button elsewhere, the closer on GEM. Repeat the
pass once under the F5 debugger. For Settings and Pickers, also select Dates,
open and close its calendar, switch to Time, press Up, then close the window.

Expected: every window disappears completely at once. No empty frame or
title bar remains, and nothing remains that is cleared but not removed. Vision
keeps running, its main window stays responsive and repaints, each window
reopens intact, and Vision later exits normally.
