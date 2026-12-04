# Background work, audio and processes

Covers Architecture Section 20: UI delivery from workers, PCM output, child
processes and physical keyboard state. Prerequisites: `vision --infinity-test`
with audible output connected (headphones or speakers) where available.

### UAT-SVC-001 — Physical keys, repeat and reset

Backends: all.

Steps: press and release letters, digits, arrows, punctuation and both Shift,
Ctrl and Alt keys. Hold a key to auto-repeat. Hold several keys and switch to
another window, click a control, or press **Modal reset**.

Expected: the Last line names each key with press, release, repeat and the
modifier mask; counters increase accordingly. Leaving focus or opening the
modal clears Held and increments Reset. On a GEM SDK without physical
release packets the window states that physical input is unavailable.

### UAT-SVC-002 — Worker progress and cancellation

Backends: all.

Steps: press **Worker** and watch progress while moving and resizing the
window and typing in the editor. Start it again and press **Cancel**.

Expected: progress percentages arrive in order on the UI thread without
freezing painting or input. Cancel reports "Worker cancelled."; completion
reports "Worker completed.".

### UAT-SVC-003 — Stereo PCM tone

Backends: all.

Steps: press **Stereo tone** with sound connected, then without an audio
device (or with output muted).

Expected: a 440 Hz tone is heard on the left and 660 Hz on the right, and the
status reports admitted blocks. Without a device the status says so
explicitly instead of hanging or crashing. Record that audible output was
checked by ear.

### UAT-SVC-004 — Child process with arguments and streams

Backends: all.

Steps: press **Child process** and wait about two seconds. Press it again and
press **Cancel** before it finishes.

Expected: the status reports exit 7, stdout containing
`argument with spaces|quote"slash\|` and stderr "helper error stream". The
cancelled run reports "Child cancelled." without leaving a running process.

### UAT-SVC-005 — Closing during background work

Backends: all.

Steps: start a worker, a tone and a child process, then close the window
immediately from its frame.

Expected: the application exits promptly. No callback runs after the window
is gone, no zombie or orphan child process remains, and no crash or
sanitizer report appears.
