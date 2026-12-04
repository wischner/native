# Configuration, resources and screens

Covers typed persistent configuration (Architecture Sections 8 and 17) and
portable resource selection. Prerequisites: `vision --uat-workbench` and
`vision --new-features`. Screens are covered by UAT-APP-008.

### UAT-CFG-001 — Launch counter persists across restarts

Backends: all.

Steps: start the workbench and note "Launch counter: N". Close it and start
it again three times. Press **Increment counter** twice and restart.

Expected: each launch adds one; each button press adds one; a restart shows
the stored value plus one. The value is stored in the platform's user
preference store (registry, `NSUserDefaults`, Haiku settings, or the XDG
configuration file) under the executable name.

### UAT-CFG-002 — Reset and errors

Backends: all.

Steps: press **Reset counter**, restart, and read the counter. Make the
configuration location read-only (or its parent directory) where the
platform allows it, press **Increment counter**, then restore permissions.

Expected: reset removes the stored value so the next read uses the fallback
(0) and the restart shows 1. A storage failure is reported as
"Configuration error: …" without crashing; restoring permissions restores
normal behavior.

### UAT-CFG-003 — Concurrent instances

Backends: all.

Steps: start two workbench instances. Press **Increment counter** alternately
in both, then restart one.

Expected: every increment is preserved; the restarted instance shows the
combined total plus one. No partially written or corrupted settings appear.
Where the desktop runs only one application at a time, record BLOCKED.

### UAT-CFG-004 — Resource profile selection

Backends: all.

Steps: start `vision --new-features` and read the first line of the canvas.

Expected: the profile names the actual platform and toolkit, the colour
class of the desktop, and which variant was selected: the monochrome icon
where the colour class is monochrome, the colour icon otherwise. The window
and canvas icon use that same variant.
