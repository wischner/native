# File and folder dialogs

Run `vision --uat-files <fixture-directory>` on each backend's matching desktop.
Prepare a writable test folder containing `notes.txt`, `README.md`, `image.png`,
`photo.jpg`, `unrelated.bin`, an extensionless `README`, and a nested folder.
Use test data: the fixture reports chosen paths without opening or writing
file contents. Native folder-creation actions still create real directories.
Record OS/toolkit, theme, scale and the build under test.

### UAT-FILE-001 — Presentation, navigation and cancellation

Backends: all.

Steps: Open each of Open file, Save file and Select folder. Inspect native fonts,
labels, button alignment, visible paths, icons and focus. Navigate into the
nested folder and back, resize where supported, and cancel with both the
button and window close. Repeat with the owner near a screen edge.

Expected: controls fit and remain legible at desktop scaling; the chooser
belongs to the owner, stays reachable, and restores owner input on cancel.
Cancellation reports no selected paths. Native appearance matches its desktop.

### UAT-FILE-002 — Compound and separate patterns

Backends: all.

Steps: Select Text in the fixture and open a file. Repeat in Save. Check that both
`notes.txt` and `README.md` are available and `unrelated.bin` is excluded or
disabled. Repeat with Images, which supplies separate `*.png` and `*.jpg`
entries. Enter the nested directory and return; repeat after cancelling/reopening.

Expected: semicolon alternatives and separate patterns behave alike. Folders
remain navigable regardless of their names. Filename case follows the backend's
native matcher; the portable wildcard matcher is ASCII case-insensitive.

### UAT-FILE-003 — Groups and all files

Backends: all.

Steps: Choose Text and images. On Windows, GTK/elementary and Mac, switch the native
file-type choice between Text and Images. On backends with one native mask,
both groups are combined. For GEM and Motif, edit the native mask to
`*.txt;*.md` and apply it. Then select All files in the fixture and reopen.

Expected: every supplied pattern is usable; no later group is discarded.
Switching a native choice changes the available files. All files (`*.*`)
includes `README` and clears preceding restrictions. One-mask backends combine
all groups; adding an all-files group there intentionally permits all files.

### UAT-FILE-004 — Open and multiple selection

Backends: all.

Steps: Open an existing permitted file and inspect the returned path. Enable multiple
selection and choose two files where supported. Repeat from a path containing
spaces and non-ASCII text. Reopen and cancel.

Expected: returned paths identify the chosen files, preserving filename text.
Windows, GTK/elementary, Mac, Haiku, SDL2 and Motif return every selected
file; Athena, OPEN LOOK, Window Maker and GEM return one. Cancellation clears
the prior result.

### UAT-FILE-005 — Save names and overwrite protection

Backends: all.

Steps: Save as a new name with an explicit extension, then as an extensionless name.
The fixture's default extension is `txt`. Prepare `existing.txt`; save as
`existing` and decline replacement, then repeat and accept it. Repeat using
`existing.txt` explicitly. Try a destination folder that does not exist.

Expected: a missing suffix is completed once. Replacement confirmation applies
to the final destination including the appended suffix; declining does not
report an accepted destination. Native panels retain their own overwrite
safeguards. Invalid destinations are rejected. The fixture itself writes nothing.

### UAT-FILE-006 — Folder selection and owner lifecycle

Backends: all.

Steps: Select the fixture folder and a nested folder. Try selecting a file, creating
a test folder where offered, and cancelling after navigation. Repeat after
changing the fixture's file filter. Close/reopen the owner between runs.

Expected: only folders are returned; filename filters do not restrict folder
navigation. No stale panel, blocked owner, crash or stray window remains.
