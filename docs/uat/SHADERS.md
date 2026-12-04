# Image shaders and the CRT terminal

Covers Architecture Section 21: portable CPU image programs and the optional
GLSL profile. Prerequisites: `vision --mouse-shaders`; for the terminal,
`vision --retro-terminal` with the complete `retro-terminal/` payload beside
Vision. Haiku needs `GALLIUM_DRIVER=softpipe`, set by its launch profile.

### UAT-SHD-001 — Portable shader effects

Backends: all.

Steps: in the mouse shader window choose **Effects → Color**, **Amber**,
**Green** and **Original image** in turn. Resize the window.

Expected: each effect visibly changes tint, scanlines and curvature on the
checkerboard source; Original image shows the unprocessed pixels. Resizing
refits the image without distortion or stale frames. Errors, if any, appear in
the editor text rather than as a blank image.

### UAT-SHD-002 — Animation and source updates

Backends: all.

Steps: choose **Effects → Animate / source updates** and interact with the
editor and menus while it runs; toggle it off.

Expected: the image animates at a steady pace while input stays responsive.
Stopping leaves the last frame displayed. CPU execution may be slow on large
windows but must not stall the event loop.

### UAT-SHD-003 — GLSL CRT terminal

Backends: all except gemix, gemix-gemd.

Steps: start the terminal. Read the banner and colour bars. Use **Display →
Amber**, **Green**, **Color**, **Original pixels**, **Toggle animation** and
**Toggle cursor hiding**. Run `echo hello` and a long-running command, and
cancel the latter.

Expected: the cool-retro-term passes (curvature, scanlines, bloom,
persistence) render over the ANSI screen. Display choices switch immediately.
Commands print their output; Cancel stops the running one. On a desktop
without OpenGL 3.3 (for example a VM without accelerated graphics), the title
shows the shader error instead of an empty window; record BLOCKED with that
message.

### UAT-SHD-004 — Unavailable GLSL is explicit

Backends: gemix, gemix-gemd.

Steps: start `vision --retro-terminal` on GEM.

Expected: the program reports that the GLSL profile is unavailable (title or
console) and exits or stays responsive; it never shows a frozen or blank
window. The portable CPU effects of UAT-SHD-001 still work on GEM.
