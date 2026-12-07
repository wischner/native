# Build System

This chapter describes the build structure that exists in the repository today.
It focuses on the current CMake workflow and the separation between the host
control tree and backend-specific build trees.

## Overview

### GEMix transport selection

Complete application menus require the matching libgem/gemd pair in SDK
`1.5.1` or later (private protocol 3, up to 256 objects and strings). Pull the
updated image, rebuild consumers and restart gemd and its clients together;
protocol-2 clients cannot use the new server. Native reports nonpositive
menu installation results and preserves the preceding menu on rejection.

Both GEMix build targets use the published `wischner/gcc-x86_64-gemix:latest`
image. SDK `1.7.0` contains GEM revision
`432364e8f9ddf6760290dbedd8478447f58745a8`: headers and Rasta-backend
libraries in `/usr/local` with `gemix-*` pkg-config files, plus `gemd`,
`resgen`, the GEM resources, and the recorded revision in
`/opt/gemix/share/metadata/gem.version`. Docker pulls the image on first use;
no local SDK image build and no sibling GEM checkout is needed.
SDK 1.5.2 uses a one-pixel compact window frame, so status bars meet the
bottom border without a gutter or extra corner strokes. Existing installs
should run `docker pull wischner/gcc-x86_64-gemix:latest`, rebuild both GEM
targets and restart the debug session. Native retains compatibility with
the earlier four-pixel frame geometry.

`docker-gemix` builds the direct AES/VDI variant in `build/linux-gemix/`.
`docker-gemix-gemd` uses the same Docker image, sets `GEMIX_USE_GEMD=ON`,
and builds in `build/linux-gemix-gemd/`. Its executable links `libgem`, not
`libaes` or `libvdi`; the separate `gemd` process owns AES/VDI and Rasta.
The SDK headers come from `gemix-aes` and `gemix-vdi` pkg-config modules,
with version 1.0.0 or newer required. The image builds GEM in Release mode;
Native Debug builds retain their own ASan/UBSan instrumentation.

The image must supply matching proxy libraries and `/opt/gemix/bin/gemd`.
`scripts/gemix/gemd-session.sh <command> [args...]` starts a private server,
exports its `GEMD_SOCKET`, runs the command, and cleans up only that server.
Its inherited framebuffer, dimensions and resource environment configure the
server. Client and server share filesystem paths for file selectors and scrap.
The proxy debug configuration invokes this wrapper around GDB through the
Rasta session runner. The direct build target remains available. Server logs go to stderr,
not GDB's MI output. GEMix runtime and window API tests also use this wrapper
when built with the proxy option, retaining their isolated test framebuffers.

### Common build flow

The project uses CMake as its build entry point.

At the root, CMake does three things:

- sets the project language and C++ standard
- builds the `native` library, the `vision` application and the `native_rc` resource compiler
- exposes Docker-backed backend targets

The top-level build flow is:

```bash
cmake -S . -B build/cmake
cmake --build build/cmake --target docker-gemix
cmake --build build/cmake --target docker-gemix-gemd
cmake --build build/cmake --target docker-x11
cmake --build build/cmake --target docker-sdl2
cmake --build build/cmake --target docker-openmotif
cmake --build build/cmake --target docker-openlook
cmake --build build/cmake --target docker-wmaker
cmake --build build/cmake --target docker-win
cmake --build build/cmake --target docker-haiku
```

This is the current reproducible path used for Linux, Windows, and Haiku
cross-builds.

The library source list selects one implementation of checkbox painting:
`check_drawing.cpp` retains the default stages for SDL2 and other backends;
Haiku instead supplies all stages in `platforms/haiku/check.cpp`. The common
`check.cpp` contains only the portable property/event model.

## Build directories

SDK mode adds `sdk-stage/` and `sdk-check/` under each backend build tree.
Final per-target archives and SHA-256 sidecars go in `build/release/`.

The repository uses separate build directories per backend:

- `build/cmake/`
  - host-side CMake control tree
  - contains generated top-level targets such as `docker-gemix`, `docker-x11`,
    `docker-sdl2`, `docker-openmotif`, `docker-win`, and
    `docker-openlook`, `docker-wmaker`, and `docker-haiku`

- `build/linux-x11/`
  - toolkit build tree for the Linux backend configured with `TOOLKIT=X11`

- `build/linux-gemix/`
  - toolkit build tree for the Linux backend configured with `TOOLKIT=GEMIX`

- `build/linux-sdl2/`
  - toolkit build tree for the Linux backend configured with `TOOLKIT=SDL2`

- `build/linux-openmotif/`
  - toolkit build tree for the Linux backend configured with `TOOLKIT=MOTIF`

- `build/linux-openlook/`
  - toolkit build tree configured with `TOOLKIT=OPENLOOK`

- `build/linux-wmaker/`
  - toolkit build tree configured with `TOOLKIT=WMAKER`

- `build/windows-mingw-w64/`
  - platform build tree for the Windows MinGW-w64 target

- `build/haiku/`
  - platform build tree for the Haiku target

These build trees are kept separate so backend-specific CMake cache data,
dependencies, and generated files do not overwrite each other.

## Docker-backed targets

The same targets accept `NATIVE_BUILD_SDK=ON` in the host control tree and
forward the release version and package identity into Docker. They build
with two compiler jobs in SDK mode. Ordinary developer targets retain their
existing behavior. F5's configure tasks reset SDK mode to OFF.

The backend builds are driven by custom targets in the top-level
`CMakeLists.txt`.

Those targets run CMake inside Docker images that already contain the required
toolchain and system headers.

`scripts/cmake/docker-build.cmake` holds a per-backend build-directory lock
across both configuration and compilation. Concurrent F5 and terminal builds
of the same backend wait for each other, preventing generated Makefiles and
`libnative.a` from being replaced during another build's link step. Different
backend directories can still build concurrently. The lock is released when
the driver exits, including on a configure or build failure.

Inside a backend build, the top-level project includes
`scripts/cmake/native-program-icon.cmake`. Its
`native_add_program_icon(<target> <png>)` generates a GEMix desktop program
icon with the SDK's `resgen`, writing `<build>/share/gem/icons/<name>.rsc` and
an install rule for `<datadir>/gem/icons`. It adds no build step on other
backends. At run time, a GEMix main window with an icon also writes a
missing program icon into the first GEM resource root. Vision uses it for the gear tile; see
[GEMix program icons](../programming-native/12-BUILDING-AND-DISTRIBUTING.md#program-icon).

- `docker-x11`
- `docker-gemix`
- `docker-gemix-gemd`
- `docker-sdl2`
- `docker-openmotif`
- `docker-openlook`
- `docker-wmaker` (depends on `docker-wmaker-sdk`)
- `docker-wmaker-sdk`
- `docker-win`
- `docker-haiku`

The images are:

- `wischner/gcc-x86_64-linux-x11`
- `wischner/gcc-x86_64-gemix:latest`
- `wischner/gcc-x86_64-linux-sdl`
- `wischner/gcc-x86_64-linux-motif`
- `native-openlook-sdk:3`
- `native-wmaker-sdk:1`
- `native-windows-winui-sdk:24.04` (local `docker-win-sdk` dependency)
- `wischner/gcc-x86_64-haiku`

The source tree is mounted into the container at the same absolute path that it
has on the host. This keeps CMake build trees and cache paths stable between
host-side and Docker-side invocation.

## Backend status from this workflow

- Runtime-tested:
  - Linux X11
  - Linux SDL2
  - Linux OpenMotif under Xvfb in its Docker image
  - Linux OPEN LOOK/XView in Docker with Xephyr and olwm
  - Linux Window Maker/WINGs in Docker with Xephyr and Window Maker
  - GEM, Rasta@SDL2 through Docker
  - Windows MinGW binaries run natively in the Windows 11 VM
  - Haiku binaries built through Docker, copied to a Haiku machine, and run there
  - Apple binaries built and run on the configured remote macOS host
- Other backends/toolkits:
  - still work in progress

## Root project structure

The root `CMakeLists.txt` adds the library and program subtrees:

- `lib/native/`
- `src/`

When tests are enabled, the root project also adds `tests/`. It defines these
executables:

| Executable | Scope | Where it runs |
| --- | --- | --- |
| `native_sdk_probe` | Full archive link, dependency discovery and relocated SDK consumer link | SDK release builds only; compiled/linked, never executed or packaged |
| `native_sdk_package_tests` | Dependency cycles/missing files, ELF runtime search paths, filename collisions, self-contained symlink copies, Windows case folding, Haiku OS boundary and relocated link order | Host Python 3; also runs before the release matrix |
| `native_wayland_runtime_tests` | Real GTK/Granite widgets; wheel-click/pixel conversion, horizontal scrolling and fractional accumulation; 120 generic-GTK live-control/theme pixel comparisons including toolbar states, equal folder/leaf row heights, retained-widget callbacks after split close, all sixteen native button edge masks, primary press/release and Ctrl/Shift/group table routing, editable-combo caret and active-row synchronization, repeated native split allocation/destruction, native signals, validation, source overlays, lazy rows, container ownership, reparenting and reentrant close lifetimes | WAYLAND and ELEMENTARY under headless Weston |
| `native_resources_tests` | Pack round trips, defaults/ranking, ownership, bounded binary and strict JSON rejection; no display | Every backend build |
| `native_resources_embed_tests` | Runs rc during the build, compiles generated C++, compares embedded bytes with the file | Hosted builds only |
| `native_rc_help`, `native_rc_bad_arguments` | CLI help and usage exit status | Hosted builds only |
| `native_core_tests` | Color, geometry, and signal behavior; no display access | Every hosted build |
| `native_mac_runtime_tests` | Stock AppKit painting, all 16 native button bezel masks and borderless corner removal, 16–48 px toolbar highlight bounds on both axes, selected Vision navigation icon contrast, retained-view shutdown guards, text/split hover cursors, ruler motion, three-button owner-sheet alerts answered with real posted clicks, composed property-dialog toolbars, native button/check/radio/toolbar theme parity in light/dark and disabled states, derived button hook, native cells and image pixels, upright alpha-blended image text, group disclosure, icon selection, accordion scrollbar ownership, split pane geometry and minimums, all tab placements/resizing, million-row native grids, viewport state and light/dark row contrast | macOS login session on remote `mike` |
| `native_motif_runtime_tests` | Pre-show graphics, editor focus/input isolation, native list metrics, accordion scrollbar containment, tree alignment, both table modes and native scrollbar dragging, grid pixels and continuous multi-selection, property foregrounds and native/custom combo and checkbox-indicator pixel parity, checkbox label alignment, settings margins/indentation, bounded repainting, code contrast, sash and divider dragging | Motif display; Docker Xvfb and the CDE Xephyr session |
| `native_openlook_property_tests` | Repeated text/choice/check replacement, native editor pixels after deferred cleanup and exposure, one-pixel row clipping and exact-fit last rows | OPEN LOOK display; Docker Xvfb/olwm or Xephyr/olwm |
| `native_openlook_runtime_tests` | Selection-only tab creation, selection, resizing, repopulation and recreation (also isolated as `native_openlook_selection_tests`); real XTest table modifiers and code-editor arrows/Tab/Escape, combo choice-menu synchronization, dot dates/colon times, native picker popup lifecycle, time-step focus exclusion during real press/release, equal rendered arrow masks through height/seconds changes, labeled search, nested page coordinates and preserved native editor pixels during background damage; radio exclusion, centered command captions after resizing and text replacement, intrinsic button height, identical partial-expose pixels, keyboard focus/text/completion, pre-show chrome construction, pane/list resizing and repeated modal/modeless teardown | OPEN LOOK display with XTest; Docker Xvfb/olwm or Xephyr/olwm |
| `native_windows_runtime_tests` | Real Win32 styles and custom-draw defaults, keyboard/clipboard, splitter dragging, paint clipping/resource lifetime, independent modeless stacking and modal exclusion, grouped/virtual grid pixels and scrolling, four-edge tabs and short vertical label sizing, status-strip resize clipping and hit-testing | Windows VM |
| `native_motif_split_tests` | Nested collection panes, collection-owned scrollbars, native sash position and resolved geometry through resizing, orientation, ratios and minimum-size clamping; reuses the Motif runtime executable | Motif display; Docker CDE Xephyr |
| `native_openlook_split_tests` | Frame-owned nested collection positions through resizing/orientation/ratio changes and multiline native editor focus; reuses the OPEN LOOK runtime executable | OPEN LOOK display; Docker Xephyr/olwm |
| `native_openlook_form_tests` | Actual Vision edit form with server-delivered XTest Tab/Shift+Tab, native X focus/caret checks through multiline Notes, editable City and date/time pickers, skipped zero-order fields, optional-field inclusion, native City typing and repeated wrapping at both ends | OPEN LOOK display; Docker Xvfb |
| `native_openlook_focus_handoff_tests` | Explicit table-to-panel focus retains the requested checkbox or button after native focus notifications; reuses the OPEN LOOK runtime executable | OPEN LOOK display; Docker Xvfb/olwm |
| `native_openlook_desktop_tests` | Initial owned-dialog focus by eligible tab order on opening/reopening, preserved focus when raised, actual Panel caret traversal and Enter delivery, zero-order defaults, Tab/Shift+Tab exclusion and absent button/check focus arrows during mouse press/release, menu focus exclusion, live tab-order changes, centered choice-stack rectangles after resizing/item replacement, and inactive menu spacer rows; reuses the OPEN LOOK runtime executable | OPEN LOOK display; Docker Xvfb/olwm |
| `native_openlook_canvas_scrollbar_tests` | Canvas-owned XView Scrollbars: created only for an overflowing axis, viewport excluding the scrollbar and leaving the corner free, silent programmatic scrolling that moves the elevator, one unit per theme line, and native scrollbar requests that scroll and notify; reuses the OPEN LOOK runtime executable | OPEN LOOK display; Docker Xvfb/olwm |
| `native_window_api_tests` | Eager resize/dither order, alpha and validation (`--image-filters` isolates them); backend-neutral window, control, layout, and model contracts, including cached window icons and aspect-preserving icon fitting; no control windows, but Haiku initializes an app-server connection for fonts and themes; `--filesystem` isolates special folders/icons, including the Haiku settings directory | Every hosted build |
| `native_image_filter_tests` | Isolated `--image-filters` mode of the window/API runner: left-to-right order, source preservation, pixel dimensions, alpha-aware edge sampling, ordered dithering and invalid arguments | Every hosted build; no display needed |
| `native_tab_order_tests` | Explicit ordering, reverse traversal, wraparound, live removal, nested and unavailable controls, Enter-as-Tab defaults and multiline exclusion; uses the window-API executable with `--tab-order` | All backends; Haiku requires app_server |
| `native_menu_runtime_tests` | Real text-widget Tab/Enter focus transfers and canvas keyboard dispatch; initial and live native check marks, silent setters, state before command notification, repeated activation, input blocking, recreation and destruction from a handler; SDL shortcut/pointer paths and tick pixels; GEM six-title menus beyond 64 objects and injected zero/negative installation/removal failures | Every supported backend; SDL dummy/software, X11 toolkit displays, GTK Wayland/elementary under Weston, GEM direct/gemd, or native Windows/Haiku/macOS desktop |
| `native_inspector_runtime_tests` | Modeless inspector creation and post-creation resizing, native checkbox/text/number input, icon/value pixels, Win32 combo paper and selection, live toolbar grow/shrink and sibling hits, all 16 SDL/Haiku/Motif border masks, arbitrary dropdown values with native popup content, cancellation/stale callbacks, scrolling and recreation | SDL2, X11, Motif, OPEN LOOK, WINGs, Windows and Haiku; native event loop, XTest on X11 toolkits |
| `native_inspector_tests` | Typed property validation, event silence, all sixteen border masks, multiple edge bars, sticky groups and exact 16x16/24x24/32x32 icon pixels | Every hosted build; gemd session wrapper for proxy GEM |
| `vision_table_uat_tests` | Vision numeric/group sorting, virtual permutation and sorted search in both directions | Every hosted build |
| `native_mac_table_header_tests` | Native sort descriptors, equal collapsed bands, widened divider tracking and cursor restoration (`--table-headers`) | AppKit on macOS |
| `native_openlook_table_lifecycle_tests` | Real scrollbar input, WM close, continued owner repaint | OPEN LOOK under olwm |
| `native_table_model_tests` | `table_model`/`table_store` behavior, native-pitch paging and scroll endpoints | Every hosted build |
| `native_code_document_tests` | `code_document` text and marker behavior | Every hosted build |
| `native_collection_runtime_tests` | Live collections, shared header-divider geometry/capture/cancellation and callback teardown, source-editor lifecycle, combo composition and four-edge tab switching; Motif/OPEN LOOK parent-child teardown; Haiku native visibility, inset-arrow geometry, scrollbar endpoints, and drawing-state checks | Registered on SDL2, Motif, OPEN LOOK, macOS, GTK Wayland and elementary; run on Haiku over SSH |
| `native_modal_runtime_tests` | SDL live nested modal sessions, synchronous file-dialog completion, message-box focus restoration, callback-safe control dispatch, and table/scrollbar/split pointer routing | Registered as a test on SDL2 |
| `native_mouse_shader_tests` | Generation-safe pointer transitions/cancellation, rich deltas, package validation, orientation/color/alpha, multipass/history, transaction rollback, copied source and recreation | All backends; inert window hooks, image drawing; no desktop cursor/raw-input claim |
| `native_surface_runtime_tests` | Live `panel` and `canvas` lifecycle: layout, nesting, scrollbar thresholds, scrolling, pointer routing, and destroy/recreate | Registered as a test on SDL2 |
| `native_new_features_smoke` | Public-API acceptance window: resource icons, portable fonts, hosted-control transitions, focus/text and icon geometry | Each backend desktop/session; SDL dummy/software |
| `native_ruler_toolbar_tests` | Ruler markers drag through the pointer, active ranges, controls hosted in a toolbar, composed text and click counting on a canvas | Every backend with a display |
| `native_owned_teardown_tests` | An owned window with child controls destroys cleanly from posted work, outside any toolkit dispatch; Haiku also checks collection attachment to nested split-pane hosts | Every backend with a display |
| `native_sdl_canvas_input_tests` | Composed text and rich mouse transitions reach a focused SDL2 canvas | SDL2 dummy video in CTest |
| `native_sdl_presentation_tests` | Accelerated renderer flags exclude a blocking vertical-refresh wait by default | SDL2 dummy video startup in CTest; policy assertion requires a desktop accelerated renderer |
| `native_sdl_control_tests` | Captured table-divider motion/release outside bounds, queued SDL Ctrl/Shift table selection, text replacement and popup synchronization, tab child lists, completion keyboard/mouse, picker availability/toggling/time steps, compact picker widths and seconds resizing, square step-button geometry and mirrored glyph pixels, equal navigation margins/search gap, list primitive pixel parity and bounded repeated-frame text uploads | SDL2 dummy/software; earlier input coverage also verified through Docker/GDB on the host X11 desktop |
| `native_sdl_composition_tests` | Final renderer pixels for panel/tab/split/canvas and accordion/panel/canvas nesting, neighboring four-edge tab strips with non-client chrome, tab switching, resizing, and video shutdown preserving separately owned audio | SDL2 dummy video with software rendering; desktop pixel readback also requires `SDL_RENDER_DRIVER=software` |
| `native_canvas_input_tests` | Actual SDL button/motion events through nested tabs and split canvases, button identity, drag/release capture and cancellation without synthetic releases | SDL2 dummy video with software rendering |
| `native_gemix_program_icon_tests` | GEMix desktop program icon: byte parity with Vision's SDK `resgen` output for the gear tile, publication to `GEM_RESOURCE_DIR/icons`, no replacement of an existing icon, silent failure for an unwritable root, and the XDG user-data fallback | GEMix direct and gemd builds; no AES session; uses Vision's generated `share/gem/icons/vision.rsc` |
| `native_gemix_runtime_tests` | Absolute displayed white/black colors (`--colors-only` isolates it), stable source-editor borders across caret changes (`--editor-frame-only` isolates it), packed/RGBA framebuffer decoding, initial desktop, menu topology/teardown, root damage, pressed feedback, popup borders, overlap/title restoration, occlusion-correct modal/modeless opening, untitled modal geometry and `1011` edges, atomic close presentation, text/source-editor input and clipboard, splitter capture, stock bitmap fonts, and original scrollbar arrow pixels in both orientations with pressed/clipped/small-button coverage | GEMix; uses a separate rasta framebuffer without requiring a viewer |
| `native_gemix_chrome_tests` | Runtime fixture in `--chrome-only` mode: client dimensions, full-width status, all four toolbar inward borders and masks, virtual-table header bottom rules, expanded/collapsed group joins, selected tab joins and splitter grip pixels. `NATIVE_GEM_PLAIN_FRAME=1` also requires the SDK 1.5.2 one-pixel compact frame with no gutter or extra corner strokes | GEMix direct and proxy; private Rasta framebuffer |
| `native_gemix_color_tests` | Runtime fixture in `--bgra-only` mode: exact BGRA colours, image alpha, subsequent lines/text, clipping, partial repaint, native-window occlusion, move/resize, immediate drawing and overlay slot reuse | GEMix direct and proxy; private Rasta framebuffer |
| `native_openlook_session_tests` | Real Vision in the `openlook-xephyr` session: opens `--collections`, uses it, closes it through olwm's window-menu **Quit** and requires the whole window gone, the owner alive and a clean exit after the main window's Quit (UAT-COL-005). `native_x_input_driver` injects XTest input on the parent display because olwm grabs the session while its menu is up | OPEN LOOK SDK image: Xvfb, Xephyr, olwm, XTest runtime and Python 3; saves `tests/openlook-session/` |
| `native_openlook_settings_quit_tests` | The same session script with the `settings` scenario: `vision --settings`, a click in the navigator list’s empty area, then on the page, then olwm Quit. Requires the complete frame gone, the owner alive, clean exit and no stale XView resource warnings (COL-001) | As above; saves `tests/openlook-settings-session/` |
| `native_openlook_pickers_quit_tests` | Opens Dates, opens/closes the calendar, switches to Time, presses Up and uses olwm Quit. Requires complete frame closure, a surviving owner and no stale-resource warnings; captures each input step (UAT-SET-003, COL-001) | As above; saves `tests/openlook-pickers-session/` |
| `native_gemix_session_tests` | Real viewer screenshot checks for AES menus/title/edges and Native content; WM close with live GDB/MI stdin, owned process shutdown, command exit status and clean MI stdout | GEMix proxy; Python 3, Xvfb, Xlib, ImageMagick and GDB from the pinned Docker image; saves `tests/rasta-desktop.png` in the backend build tree |
| `native_gemix_input_tests` | Actual Rasta packets through `app::run`: rapid focus clicks, typing/clipboard, forward/reverse form wrap and old-focus repaint, Space check/button activation, matching GEM form field/picker/button heights with compact property/toolbar geometry retained, picker arrow/Enter/calendar navigation and one-pixel frame checks, editable combo visible-text synchronization and mouse/F4/Alt+Down opening and arrow/Enter/Escape/Tab handling, SDK file/save/folder/alert acceptance and restored owner input, fresh combo/tab-list input, calendar activation/toggling, selected time components and square-arrow pixels, framed embedded fields, navigator spacing, final property rules, stippled modal-owner text, actual splitter cursor bitmap restoration, collection scrolling/capture, property editing, and toolbar activation/recreation | GEMix direct and proxy; private framebuffer and UDP viewer endpoint, no graphical viewer required |
| `native_x11_runtime_tests` | Visible single-line/search glyph pixels, real copy/paste, typed-match popup checkmarks, six-pixel labeled-search/navigation spacing, real calendar selection and holiday disabling, equal time arrows and selected-component steps, nested-grid shrink allocation queries, group-bottom pixels, pre-show graphics, real Ctrl/Shift table selection, native text replacement and Enter commits, full-row selection, grow/shrink layout, idle repaint counts, collection/table edges, bottom rows, bordered full-width combo menus with hover/selection, four open tab joins, individual menu borders without a full-width rule, teardown, centered message buttons/shells with edge and hidden-owner placement, server modal grabs, all three native file/folder panels, live bordered-pane drag, and window-icon publication, replacement and clearing through `_NET_WM_ICON` and `WM_HINTS` | X11; X server (including private Xvfb) and the image's XTest runtime |
| `native_x11_scrollbar_tests` | Stock Xaw widget identity, minimum-size thumb hit testing, primary grab offsets, page-up/down track clicks, table/icon/tree/canvas ranges, million-row endpoints, horizontal scrolling, signed canvas origins, real middle-button scrollbar dragging, header-divider dragging outside the table, and automatic/policy hiding | X11; X server and the image's XTest runtime |

The macOS runtime target includes `native_mac_presentation_checks.mm` and
Vision's property-dialog source, so pointer/theme comparisons and composed
toolbar checks exercise the actual gallery implementation.

Portable runtime executables are built on each applicable backend; SDL2
registers them with `SDL_VIDEODRIVER=dummy`. GEMix and X11-specific tests are
registered only for their respective builds. Toolkit sessions can also run
portable runtime binaries by hand; each closes its own window. When using
the X11 image's `xvfb-run` as a Docker command, pass Docker `--init` so X-server
readiness signals are delivered normally.

### Monochrome X11 runtime session

After `docker-x11`, launch the gallery under TWM inside a dedicated nested X server:

```bash
bash scripts/linux/x11/run-twm.sh
```

The host needs only Docker and a display. Xephyr, TWM, the X utilities and
GDB come from the published `wischner/gcc-x86_64-linux-x11` image:
`run-twm.sh` hands itself to `docker-debug.sh` as the session command and
raises the session inside the container. `NATIVE_X11_IMAGE` selects another
image. The script starts a nested server on the first free display from
`:10` through `:99` and loads only that display's black/white resources and
the repository's TWM configuration (`twmrc-bw`: black/white `Color` block,
`fixed` fonts, two-pixel borders). Then it runs Docker-built Vision.
`NATIVE_X11_DISPLAY=:11` selects another free display; an explicitly
requested occupied display is refused. `NATIVE_X11_SCREEN=1920x1080` sets
the desktop size (default 1280x900, before scaling). No host X resources or personal TWM
files are changed. TWM uses automatic placement over a 50% stippled root.
The desktop is strictly black and white, but the server keeps the host's
color depth: Xephyr supports only depths 8, 16 and 24, so a 1-bit screen is
not available, and application images keep their colors.

The session follows the host desktop scale, read from the host `Xft.dpi`
(or `NATIVE_X11_DPI`) as `Xft.dpi / 96` in quarter steps. GNOME with
`xwayland-native-scaling` shows X clients in device pixels, so an unscaled
1280x900 Xephyr would appear at half size on a 2x monitor. When the image
provides Xwayland 23.1 or later and the host runs Wayland, a rootful
Xwayland of 1280x900 is used instead, and the compositor scales it like any
unscaled program. `docker-debug.sh` forwards the Wayland socket for this
session only. Otherwise Xephyr gets a 1280x900 screen multiplied by the
factor and the host value as its `Xft.dpi`, so the X11 backend scales itself
(see [Painting](PATTERNS-PAINTING.md)). TWM's spacing, icon manager and root
stipple are scaled to match. Its border widths stay as configured, and
`fixed` is replaced by the nearest installed bitmap size, such as Lucida
Typewriter 26 at 2x. The image's `xfonts-75dpi`, `xfonts-100dpi` and
`xfonts-terminus` (from image 1.4.0) provide those sizes. The local server accepts local clients without X
authentication (`-ac`) and disables TCP listening; use only on a trusted
host. Without arguments it runs Vision. With arguments it runs the supplied
debugger, keeping stdout exclusively for GDB/MI and session diagnostics on
stderr. The X11 F5 configuration uses this same wrapper and waits for TWM
before starting GDB. Closing Vision in standalone mode, or ending GDB in
debug mode, cleans up only that session's TWM and nested server.

The current top-level project does not build generated API documentation.
The manuals in `docs/manuals/` are maintained as source documentation only.

## SDK releases

[release-sdk.yml](../../../.github/workflows/release-sdk.yml) runs on pushes of
tags matching `v<number>.<number>.<number>`, for example `v1.2.3` or
`v12.34.56`, and manually through **Actions → Release SDKs → Run workflow**.
For a manual run, leave the optional `tag` input blank to build the selected
branch and download SDKs from the run's artifacts. These builds use `v0.0.0`
in package filenames and never create or update a GitHub Release. To publish
a release manually, enter an existing numeric release tag instead; that tag
supplies the source, regardless of the selected workflow branch. The workflow
must be on the repository's default branch for GitHub to offer the manual
trigger. The initial job resolves the selected source commit and both build
matrices check out that same commit. Manual and automatic runs for the same
tag share a concurrency group and publish to the same release.
Prerelease suffixes do not match. An anchored shell check validates the tag
before any builds start; a nonexistent tag fails checkout.

Eleven Docker jobs cover Wayland, elementary, X11, SDL2, OpenMotif, OPEN LOOK,
Window Maker, direct GEMix, GEMix/gemd, Windows MinGW and Haiku. One GitHub
macOS job uses `macos-15-intel`, AppleClang and the Apple SDK, with
`CMAKE_OSX_ARCHITECTURES=x86_64`. macOS release packages target Intel only. Amiga is excluded because it has no Native
backend. Each job uploads its own archive and checksum as workflow artifacts.
For tagged builds, only after all 12 build jobs succeed does the release job verify
checksums and attach all 12 separate archives to the tag's GitHub Release.
Untagged manual builds skip this publication job. A tagged rerun updates
assets with the same names. Only that final job has `contents: write`.

`NATIVE_BUILD_SDK=ON` selects a library-only Release build with a link probe,
instead of Vision, the resource compiler and desktop runtime tests. It does
not change the public library. `scripts/release/sdk.cmake` requests CMake's
file API and creates `native_sdk_probe` and `native_sdk_package`.
`scripts/release/package_sdk.py` reads the resolved consumer link line,
preserves link order, and copies the public header tree, `libnative.a`, direct
link dependencies and recursively discovered ELF/PE runtime libraries. The
ELF scan follows each library's RPATH/RUNPATH, including `$ORIGIN`, to find
private dependencies such as PulseAudio's common library. PE imports are
matched case-insensitively and packaged under the library's own spelling,
also on case-insensitive build hosts. The
GNU probe links the whole Native archive; Apple uses `-force_load`. Cross
targets use their own objdump; no target executable runs on the build host.
Missing dependencies or conflicting flattened library names fail packaging.

Dependency and license copies preserve file contents and permission bits,
without importing host filesystem flags or extended attributes. In
particular, macOS system notices may carry protected flags that cannot be
applied inside an unprivileged GitHub runner's staging directory. The shared
copy path is architecture-independent; its regression
simulates a rejected metadata copy and checks contents, permissions and hashes.

The package includes a relocatable `lib/cmake/Native/NativeConfig.cmake`,
Windows manifest resources/bootstrap DLL where applicable, available license
notices, a dependency manifest and runtime guidance. No demos, Vision assets,
test binaries, compiler or private toolkit headers are included. Toolkit
headers are unnecessary for the pure C++ public API. OS components (glibc,
Windows system DLLs, Apple frameworks and Haiku system runtimes) remain target
prerequisites. Graphics drivers, desktop servers, GTK schemas/themes/language
data, fonts and GEM resources/server also remain target environment data.
Optional Linux ALSA/EGL/GLX libraries are included when available; optional
Haiku OSMesa remains a target installation dependency.
Haiku sysroot OS libraries are included for linking; their own runtime
dependencies, such as ICU and the compiler runtime, come from Haiku. The
cross SDK does not contain a complete Haiku installation.

Before archiving, the packager moves the SDK and configures and links a fresh
consumer using only `find_package(Native)` and `Native::Native`. This checks
the package's headers, link interface and relocation. It is a compile/link
check, not a desktop runtime acceptance test. `manifest.json` records compiler,
target, dependency sources/hashes, OS requirements and missing optional
services. Archives are named `native-v1.2.3-linux-x11-x86_64-sdk.tar.gz`, with
an adjacent `.sha256` file; every target has its own archive.

Reproduce one package through Docker:

```bash
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release \
  -DNATIVE_BUILD_SDK=ON -DNATIVE_SDK_VERSION=v1.2.3 \
  -DNATIVE_SDK_ID=linux-x11-x86_64
cmake --build build/cmake --target docker-x11
```

Return to normal development with `-DNATIVE_BUILD_SDK=OFF`. SDK mode suppresses
runtime test creation without requiring changes to ordinary test sources.
The workflow uses fresh checkouts, so each package contains only its target.

## Core library target

The `native` library is defined in `lib/native/CMakeLists.txt`.

The shared target contains portable code such as:

- geometry
- screen metadata
- application startup
- common graphics state

The same target is then extended by platform and toolkit subdirectories.

## Platform selection

Platform code lives under `lib/native/platforms/`.

The platform subtree is selected with standard CMake platform variables:

- `WIN32`
- `HAIKU`
- `APPLE`
- `UNIX`

On Linux, the platform layer is combined with a toolkit layer.
On Apple and Haiku, platform-specific source sets are used.

## Toolkit selection

Toolkit code lives under `lib/native/toolkits/`.

The active toolkit is selected through the cached `TOOLKIT` variable in
`lib/native/toolkits/CMakeLists.txt`.

Only one toolkit subtree is added per configured build tree.

That is why Linux toolkit builds use different directories instead of sharing
one `build/` directory.

Windows and Haiku do not use the toolkit selector in the current build path.

## Vision application

The `vision` application is defined in `src/CMakeLists.txt` and links against
`native`. It is the repository's only executable program.

Each backend-specific tree places it in its `src/` build directory:

- `build/linux-x11/src/vision`
- `build/linux-gemix/src/vision`
- `build/linux-sdl2/src/vision`
- `build/linux-openmotif/src/vision`
- `build/linux-openlook/src/vision`
- `build/linux-wmaker/src/vision`
- `build/windows-mingw-w64/src/vision.exe`
- `build/haiku/src/vision`

## VS Code Debug workflows

Every launch entry builds Vision with `CMAKE_BUILD_TYPE=Debug` and starts a
debugger in the environment that owns the backend. Select a configuration in
the VS Code Run and Debug view and press F5.

| Configuration | Execution target | Debugger |
| --- | --- | --- |
| Linux X11 | Local Docker container, dedicated monochrome Xephyr/TWM display | GDB through Docker |
| Linux SDL2 | Local Docker container and local display | GDB through Docker |
| Linux OPEN LOOK | Docker container, Xephyr/olwm session | GDB through Docker |
| Linux Window Maker | Docker container, Xephyr/Window Maker session | GDB through Docker |
| Linux GEMix | Docker container with image-provided SDL2 Rasta | GDB through Docker |
| Linux Motif/CDE, Xephyr | Docker container, Xephyr/CDE session | GDB through Docker |
| Windows | Windows 11 VM, interactive autologon desktop | Docker MinGW GDB through SSH to native Win64 GDBserver |
| Haiku | `Haiku` KVM guest | GDB over SSH |
| macOS | VM host `mike` | LLDB over SSH |

The X11 and SDL2 debugger pipes keep the program inside their build images.
This is important because a Debug binary can depend on the sanitizer runtime
supplied by that image rather than the version installed on the host. The X11
pipe first creates the nested monochrome session and forwards that `DISPLAY`;
SDL2 keeps the host display. Both forward the X11 socket and active Xauthority
file. Select **Linux X11, Xephyr** for this X11 F5
workflow; its Docker build task and executable path are unchanged.
The X11 profile disables LeakSanitizer's exit-time leak scan under GDB
(`ASAN_OPTIONS=detect_leaks=0`), since it cannot run under ptrace; address
and undefined-behavior checks remain enabled.
The **GEM, Rasta@SDL2** profile uses `scripts/gemix/debug-pipe.sh`
to run the image-provided SDL2 Rasta viewer, gemd and GDB in one container.
`scripts/gemix/rasta-session.sh` owns a private 32-bit framebuffer and starts
the viewer and server with inversion off. AES chrome and portable controls
therefore display the same white paper and black ink. The runner supervises
both viewer and debugger exits: closing Rasta terminates its owned process
session, including GDB, gemd and Vision, even while MI stdin remains open.
Command exit status is preserved. `gemd-session.sh` owns the server; logs go
to stderr, keeping GDB/MI stdout clean. The local GEMix launch profile is
removed. OPEN LOOK uses `docker-debug.sh --session openlook-xephyr`
to start GDB in the build image with Xephyr and olwm. Window Maker uses the
same pipe with `--session window-maker-xephyr` and the Window Maker build image.

### Development-host preparation

The development host needs:

- VS Code with the Microsoft C/C++ extension for `cppdbg` configurations.
- CMake, Docker, GDB, SSH, SCP, rsync, and libvirt's `virsh`.
- TCP port 31337 available on loopback for the Windows VM SSH debug tunnel.
- Permission to use Docker and to start the required libvirt domains.
- The Docker images named by the top-level CMake project. In particular, the
  GEMix image must contain its runtime resources; Native does not mount a
  repository-owned resource directory.

### Windows VM preparation

The Windows library propagates a Common Controls v6 manifest resource into
consuming executables. This enables operating-system visual styles, not a
library-painted skin. The backend uses Windows 10 API declarations. Settings
navigation hosts the real WinUI NavigationView through Windows App SDK 1.8.
`docker-win` depends on `docker-win-sdk`, which builds the pinned Ubuntu/GCC 13
image and generates native C++/WinRT projections. Wine is used only for the
build-time metadata generator. `scripts/windows/winui/install-sdk.py` records
SHA-256 checksums and exact NuGet/MSYS2 versions, including Windows SDK
contracts 10.0.26100.1 and C++/WinRT 3.0.260818.1. Extracted SDK license
notices remain in `/opt/native-winui/licenses`. F5 deploys the App SDK bootstrap DLL beside
Vision and checks the guest's installed x64 Windows App Runtime 1.8.

**Windows 11, VM** retains the `docker-win` Debug build and
deploys its executable, MinGW DLLs and native Win64 GDBserver through SSH.
The guest is reached through `ssh whiskey`; SSH configuration supplies its
account and key. Optional `WINDOWS_VM_DOMAIN` enables libvirt startup.
`Native-Vision-Debug` is an interactive-user scheduled task: Vision runs on
the visible Windows desktop, not SSH's session 0 and not Wine. The debugger
wrapper waits for its loopback SSH tunnel before starting the desktop server.
A workspace-specific SSH control socket lets normal and post-debug cleanup
close an orphaned tunnel without touching unrelated port owners. It cleans up
only its deployed debug processes when GDB exits; a post-debug task handles forced adapter
termination. It leaves Windows running. Source breakpoints work, but
interrupting a running GUI remains an open debugger issue; close Vision's
window to end a running session cleanly.

Windows preparation uses Python 3.11+ to compare content hashes and transfer
only changed deployment files. A debug-section-free staging executable under
`build/windows-vm/` reduces transfer size; GDB still reads the full local
`build/windows-mingw-w64/src/vision.exe`. The desktop launcher caches loaded
DLL versions for the next preparation's local GDB sysroot. Windows revision
changes invalidate that cache. Its scheduled action uses Windows Script Host
to start PowerShell hidden, and the Windows-specific F5 tasks keep terminal
output in the background.

The one-time key-only SSH setup, host-key verification, guest firewall rule,
connection overrides and exact deployed paths are documented in
[Windows VM Runtime](../../notes/WINDOWS-VM-RUNTIME.md). `prepare.sh` copies
the exact runtime DLLs reported by the Docker cross-compiler; no host Wine
installation is involved. The original Wine helper scripts remain historical
tools and are not referenced by any F5 configuration or task.

### Docker OPEN LOOK preparation

Select **Linux OPEN LOOK, Xephyr**. F5 builds the
`docker-openlook` target into `build/linux-openlook/` and runs the image's
GDB through `scripts/linux/docker-debug.sh --session openlook-xephyr`.
The `native-openlook-sdk:3` image supplies XView, OLGX,
Xephyr, olwm, fonts, X utilities and GDB. No guest setup is required.

`docker-openlook-sdk` builds this local image from the pinned SDK 1.7.0 base
and `scripts/linux/openlook/menu-spacing.patch`. Blank inactive menu rows use
half the OLGX button height, matching desktop separators without lines.
SDK 1.7.0 packages OpenLook revision
`ae905ff0ac711ffa2597107a89a768a58aa39830`, including the public
`olgx_draw_button_aligned()` extension. Its development headers,
libraries and `xview`/`olgx` pkg-config files remain under `/usr/openwin`;
configuration lives in `/etc/openlook`. The pkg-config package versions
still report `1.0.0`; the image's `org.opencontainers.image.openlook.revision`
label identifies the upstream revision. Native's existing
`window_fit_height()` call uses the updated compact menu-panel fitting.

CMake pins this SDK independently of the general `DOCKER_TAG` setting and
migrates the stock `latest`, `1.4.0` and local SDK 1/2 image defaults. Custom
image selections remain supported through `DOCKER_IMAGE_OPENLOOK`, the F5
image argument and `OPENLOOK_IMAGE` for standalone launches.
Reconfigure `build/cmake`, rebuild
`docker-openlook`, and restart sessions when upgrading an existing checkout.

The pipe forwards the host X11 socket and Xauthority file and allocates free
nested displays. The image helper starts Xephyr and olwm, runs GDB, and cleans
up its session when debugging ends. If the host display is unavailable it
uses an Xvfb parent. Debug builds retain ASan/UBSan; the launch profile disables
LeakSanitizer under ptrace. Standalone execution uses:

```bash
./scripts/linux/toolkit-session-run.sh openlook ./build/linux-openlook/src/vision
```

### Docker Window Maker preparation

Select **Linux Window Maker, Xephyr**. F5 builds `docker-wmaker` into
`build/linux-wmaker/` and starts the image's GDB through
`scripts/linux/docker-debug.sh --session window-maker-xephyr`.
`native-wmaker-sdk:1` supplies the compiler,
WINGs/wraster libraries, font stack, Xephyr, Window Maker and GDB.

The pipe forwards the X11 socket and active Xauthority file, choosing free
nested displays. The image helper starts Xephyr and Window Maker and cleans
up when GDB exits. Without a reachable host display it uses an Xvfb parent.
Debug builds retain ASan/UBSan; the launch profile disables LeakSanitizer
under ptrace. Standalone execution uses:

```bash
./scripts/linux/toolkit-session-run.sh wmaker ./build/linux-wmaker/src/vision
```

### Motif/CDE Xephyr session

Select **Linux Motif/CDE, Xephyr** for F5. It builds with
`docker-openmotif` and starts GDB through `scripts/linux/docker-debug.sh
--session cde-xephyr` in `wischner/gcc-x86_64-linux-motif:latest`.
The image supplies CDE, Xephyr, development headers and libraries.
The executable is `build/linux-openmotif/src/vision`; no CDE VM or SSH
setup is required. ASan/UBSan remain enabled; LeakSanitizer is disabled
under GDB. For standalone execution:

```bash
./scripts/linux/toolkit-session-run.sh openmotif ./build/linux-openmotif/src/vision
```

The image's `cde-xephyr` helper starts the full CDE desktop and runs the
command as its CDE user. Container root starts the required RPC services;
Docker's default network isolates those services from host RPC ports.
The runner forwards the host X socket and Xauthority, assigns separate
nested displays, and uses the helper's headless Xvfb fallback when the
host display is unavailable.

### Haiku preparation

The Haiku configuration expects:

- A libvirt domain named `Haiku`.
- The SSH alias `hotel`, authenticated without an interactive password prompt.
  `ssh hotel` must open the guest shell; the SSH configuration owns its user,
  address and identity settings.
- GDB at `/boot/system/bin/gdb` and the SSH server enabled in the guest.
- A graphical Haiku session for the same user.

The launch profile is named **Haiku, VM**. Its start, directory preparation,
SCP deployment and SSH debugger transport all use the `hotel` alias.
The 2026-10-21 connection verifies hostname `hotel` and GDB at the configured
path; see the [remote runtime note](../../notes/HAIKU-REMOTE-RUNTIME.md).
F5 starts the guest if necessary, waits for SSH, cross-builds the Debug binary,
creates `/boot/home/Projects/native/run`, copies Vision there, and starts GDB
inside the guest. Source files stay on the development host; the debug symbols
retain their absolute host paths so VS Code can open them locally.

### macOS preparation

The macOS remote build checks Apple Command Line Tools and CMake before
source synchronization, including `~/Applications/CMake.app` in its search
path. CMake probes `std::jthread`/`std::stop_token` and enables libc++
`-fexperimental-library` on Apple SDKs only when required.

The macOS configuration expects `ssh mike` to connect without a password and the
Mac to have an active graphical login. Remote Login must be enabled. The Mac
needs rsync, Clang, LLDB, and CMake either in Homebrew, `/usr/local/bin`, or the
CMake application bundle.

The terminal launcher stops at entry to install its process-exit listener,
then continues under interactive LLDB. Breakpoint/crash stops retain the
prompt; final process exit closes the debugger and SSH session automatically.

LLDB also needs Developer Tools authorization. Run this once in a local
terminal on the Mac:

```bash
sudo /usr/sbin/DevToolsSecurity -enable
sudo /usr/sbin/dseditgroup -o edit -a tomaz -t user _developer
```

Log out and back in if group membership was added by the second command. The
debug helper checks Developer Tools authorization and prints the enable command
instead of hanging on an invisible remote authorization prompt.

F5 synchronizes the source to `/Users/tomaz/Projects/native`, configures and
builds `build/macos-debug`, then runs the foreground application bundle at
`src/vision.app` under LLDB in the VS Code terminal. Log in to the Mac directly
when its graphical display is needed. The `MAC_REMOTE_HOST`, `MAC_REMOTE_USER`,
`MAC_REMOTE_BASE`, and `MAC_REMOTE_PROJECT` environment variables can override
those defaults.

## Summary

- CMake is the build entry point.
- `build/cmake/` is the host control tree.
- Reproducible backend builds run inside Docker; desktop-specific F5 builds run
  natively in the configured guests.
- Backend build trees are separate on purpose.
- The root project builds the library and Vision, not generated API docs.
- Runtime verification currently covers Linux X11/SDL2/OpenMotif, OPEN LOOK in
  Docker, Window Maker in Docker, the native Windows VM, Haiku deploy-and-run over
  SSH, and Apple on the configured remote host.

## Background-service regression targets and consumers

| Target | Coverage | Runtime |
| --- | --- | --- |
| `native_infinity_tests` | Physical pairing/consumption/reset and bounded scoped UI delivery, including concurrent close, reentrant destruction and recreation | All hosted backends; inert native hooks, no display |
| `native_audio_queue_tests` | Production PCM queue with deterministic private device factory: copied data, stereo frames, bounds, silence, failure and reopen | All hosted backends; no audio device |
| `native_configuration_tests` | Typed defaults/conversion, immediate writes, cache counts/expiry/reload, failures, argv-derived/explicit application names, captured namespaces and concurrent shared handles | All selections; instrumented backend, no desktop |
| `native_configuration_storage_tests` | Real platform representation, concurrent processes, isolated namespaces; file corruption preservation and Linux XDG precedence/publication failures | All selections; no desktop |
| `native_process_tests` | Real child launch, quoting/environment, simultaneous bounded output, cancellation and reaping | All hosted backends; self-contained child modes |
| `native_keyboard_runtime_tests` | Real SDL input dispatch, explicit Tab order and Enter-as-Tab editing isolation, focused-editor isolation, and audio survival across loop shutdown | SDL2 dummy video/software renderer and dummy audio |

These tests are registered with CTest and a timeout. Cross-build executables
run on their target OS; a successful cross-build is not a runtime pass.
`vision --infinity-test` is the public-API manual acceptance surface on every
backend, with held-key counters, stereo tone, progress/cancel and child tests.
GEMix explicitly reports physical keyboard unavailability. Device playback
and actual desktop focus remain manual acceptance checks.

When included through a parent's `add_subdirectory()`, Native builds only
its library; Vision, tests and Docker targets remain top-level entry points.
The parent owns its GUI target, platform launcher and Docker invocation.


The optional image-shader authoring tool is `scripts/shaders/package.py`. It
requires Python 3's standard library only and writes `native-image-1` packages
shared by every backend. Python and shader translation libraries are not
runtime/link dependencies; the interpreter sources are compiled in the ordinary
`native` target. Vision embeds the independent CRT test package at configure
time and exposes it through `--mouse-shaders`. See the
[image-shader chapter](../programming-native/20-IMAGE-SHADERS.md) for authoring.

The standard-library package compiler also has deterministic output and hostile
expression tests: `python3 tests/native_shader_package_tests.py`. These do not
build a host C++ executable or replace the Docker CTests.

| Terminal test | Coverage | Runtime needs |
| --- | --- | --- |
| `native_terminal_screen_tests` | Incremental ANSI/color/cursor/erase/scroll state, portable font pixels and CRT history, shaded bezel, glass reflection/recess and power-indicator pixels | Every backend; external asset fixtures |
| `native_retro_terminal_smoke` | Production Vision window, native editor/button siblings, host-shell output, real shader output, hidden cursor and posted close | Linux CTest: SDL dummy, X11-family Xvfb, GEMix direct/gemd; same CLI is available for target desktop checks |

Vision's post-build step copies `src/assets/retro-terminal/` beside the executable,
including attributed shader source, package, font and license files. Preserve
that directory during VM deployment. The test mode does not change the normal
Vision launch configuration.


| Test | Coverage | Backend |
| --- | --- | --- |
| `native_settings_model_tests` | Search filtering and retained page selection, Gregorian values, availability rules, stable IDs and silent setters | All selections |
| `native_settings_runtime_tests` | Native picker callbacks, rejection rollback, search, visible WinUI island creation and Win32 picker text padding, AppKit source-list sections/calendar popover, standard text-field picker heights, text-only date mode, compact centered time stepper and adaptive control colors, page switching/recreation; GTK navigator texture pixels and compositor grow/shrink allocation; Athena native navigator row widths/sensitivity, editable date/time commits, calendar captions/availability and popup toggling | Native display; SDL dummy and GEM framebuffer supported |
| `native_glsl_context_tests` | EGL/GLX handoff, API and draw/read restoration, repeated activation, creation/activation rollback and destruction with an active image context | Linux; deterministic shared driver fixtures, no display/GPU required |
| `native_desktop_glsl_context_tests` | Real WGL/CGL caller-context preservation, repeated activation, nesting rejection, idle leave and entered teardown | Windows/macOS; skips with code 77 when desktop OpenGL is unavailable |

The two settings CTests run the `native_settings_tests` executable, with
`--runtime` selecting the native display/lifecycle fixture.

The private driver fixture is loaded only by this test through its CTest
`LD_LIBRARY_PATH`; it is never linked into or deployed with Native or Vision.


## Amiga runtime qualification

`docker-amiga-check` configures the standalone `tests/amiga_toolchain/` project
with `scripts/cmake/toolchain-amiga.cmake` into `build/amiga-toolchain/`.
It is a diagnostic prerequisite and does not configure the `native` target or
Vision. No Amiga launch profile is supplied because no Amiga GUI binary exists.

The default `DOCKER_IMAGE_AMIGA` is
`wischner/gcc-m68k-amiga@sha256:7622740b8aaa5c1a5444ec3ccf04e9506f71375300b0946e1382d67c56692cff`.
The toolchain settings select m68k/68000 and libnix `nix20`. Configuration
attempts both compile/link checks, writes their complete diagnostics and fails
explicitly if either fails. The measured image has GCC 16.1.1b with thread
model `single`: C++20 worker/mutex types are omitted, and filesystem linking
also fails. The complete evidence and repair gate are in
[ADJUST.md](../../ADJUST.md), A00. A different repaired compiler image can be
selected through the host cache's `DOCKER_IMAGE_AMIGA` setting.

| Standalone executable probe | What it qualifies |
| --- | --- |
| `native_amiga_thread_probe` | Real mutex/jthread ownership, notification and stop-aware cancellation; links `pthread` |
| `native_amiga_filesystem_probe` | Streams, per-run scratch-directory creation, rename, traversal, metadata and cleanup |

These targets are generated only after both checks link. They are not
registered as another backend's CTests and are not included in Native's test
counts. Compile/link success still requires target runtime qualification.
Run the filesystem probe with a writable scratch directory, default `RAM:` on
Amiga. The same sources were verified on a hosted C++20 runtime to check the
qualification harness itself. A CLI/API emulator does not prove native UI or
hardware behavior. This target currently fails and does not add an Amiga build
selection to the library.

## Adjustment regressions

| Test | Purpose |
| --- | --- |
| `native_lifecycle_tests` | Shared allocation/hook rollback, retry, create/paint deletion and expired drawer-state guards |
| `native_glsl_renderer_tests` | Real GLSL later-pass history, reset/resize, failed tick retry and extent/allocation limits; explicit skip if no context |
| `native_motif_allocation_tests_0..2` | Toolkit-only baseline, selection and notebook allocation controls; no Native linkage |
| `native_openlook_allocation_tests_0..3` | Toolkit-only baseline, PANEL_TEXT, owned menus and PANEL_MULTILINE_TEXT/TextSW input/menu allocation controls; no Native linkage |
| `native_wmaker_repaint_tests` | Deferred, coalesced collection repaint; cancellation across recreation; no redundant backing-copy replies; keyboard delivery during notification bursts | Window Maker display; Docker Xephyr |
| `native_wmaker_allocation_tests` | Toolkit-only WINGs font creation, measurement, drawing and native widget retention control; no Native linkage |
| `native_file_filter_api_tests` | Shared file-dialog normalization, compound masks and cached properties (same executable as window API tests) |
| `native_file_dialog_tests` | Motif/WINGs native open/save file-list alternatives, second groups, owner centering and cancellation |
| `native_mac_file_dialog_tests` | AppKit native type choices, compound and arbitrary wildcards, all files, folder exclusion |
| `native_openlook_file_dialog_tests` | XView enabled file-list rows for compound masks and multiple groups; native folder navigation |
| `native_classic_control_tests` | Window Maker/Motif/GEM table modifiers, completion input, editable-combo synchronization, joined date/time fields, disabled holidays, calendar toggle/reopen/day selection and Motif outside-click dismissal after typed dates, Motif square-button visibility after relayout and selected hour/minute/second stepping, navigation search; WINGs additionally checks first-open editor input, actual I-beam pixels, native list sections/icons, symmetric margins, compact dates and framed calendars; X backends also check standard modal-panel centering |
| `native_worker_shutdown_tests` | Retire a blocked worker without blocking its caller; join independently of UI turns |
| `native_close_runtime_tests` | Actual native close cancellation then acceptance on every existing backend |
| `native_owned_close_runtime_tests` | Same executable with `--owned-collections`: a used owned window holding the collection controls receives the native close and must vanish as a whole — portably and, on X backends, as an on-screen window — while its owner keeps running (UAT-COL-005) |
| `native_haiku_glsl_context_tests` | Real OSMesa core contexts, binding order, retired outer peers, viewport preservation and untouched foreign bindings; explicit skip when the runtime is unavailable |
| `native_haiku_dispatch_tests` | Haiku code-border pixels across caret/focus/partial repaints, wheel direction on both axes, canvas/code-editor navigation, visible-frame preservation during repaint, activation/control focus, menu-aware client sizing, two-window paint/resize with 100 posted updates, callback serialization and shutdown |

Motif runtime/allocation tests use full allocation unwinding and only the
independently reproduced `XtOwnSelection`, `XtDisownSelection` and
`_XmSFAddNavigator` exceptions. XView suppresses only its independently
reproduced `win_add_drop_interest` node. Native's menu-item allocations remain
checked; explicit `MENU_RELEASE` ownership fixes that leak. These are SDK
exceptions, not a claim of leak-free upstream toolkits.

WINGs close/allocation tests except only independently reproduced WMCreateFont/WMWidthOfString
retention, with full allocation unwinding. The hosted GNU Debug Linux
native_glsl_renderer_tests conditionally preloads ASan followed by Mesa's
swrast_dri.so when present: keeping vendor driver metadata rooted avoids
unload-only bookkeeping leaks while Native remains leak-checked. The EGL/GLX
loader likewise keeps vendor dispatch/TLS code resident with RTLD_NODELETE
where available. Contexts, surfaces and owned display leases still release.
No leak suppression or detect_leaks=0 is applied to the real-renderer test.
The renderer fixture has inert window hooks and runs directly even for gemd;
it does not preload the driver into an unrelated server-launch shell.

Cross-built mouse_shader tests accept --data PATH for tests/data fixtures;
terminal_screen tests accept an asset-directory argument. Copy these fixtures
to target hosts along with the executables. --benchmark is an explicit opt-in
for the mouse/shader timing run, not part of the ordinary regression suite.
Windows/macOS real-context tests and the real-renderer test use skip code 77
when a suitable context is unavailable; a skip is not GLSL acceptance.

Haiku GLSL uses the optional runtime libOSMesa.so.8 and OpenGL 3.3 core; its
adapter resolves C entry points dynamically so the Docker SDK needs no Mesa
headers or link library. The supported test environment sets
GALLIUM_DRIVER=softpipe for native_haiku_glsl_context_tests and
native_glsl_renderer_tests. Mesa 22.0.5 llvmpipe's generated vertex code faults
on the configured VM, and Native diagnoses that known combination before drawing.
The Haiku F5 profile supplies the same per-process environment. No global VM
setting or application environment is modified by the library. Copy the normal
Vision assets and use the same setting for --retro-terminal --terminal-smoke.

## GTK 4.14 Wayland and elementary OS

`TOOLKIT=WAYLAND` selects GTK 4.14's GDK Wayland backend. `TOOLKIT=ELEMENTARY`
selects the same private adapter plus Granite 7's C interface. The implementation
is C++ throughout. It neither includes Xlib nor falls back to X11. The optional
image-shader adapter uses EGL and omits GLX discovery for these selections.

```bash
cmake -S . -B build/cmake
cmake --build build/cmake --target docker-wayland
cmake --build build/cmake --target docker-elementary
```

Both targets first build `docker-wayland-sdk` from
`scripts/linux/wayland/Dockerfile`, tagged `native-wayland-sdk:24.04`.
`DOCKER_IMAGE_WAYLAND` overrides that local image name. The pinned Ubuntu 24.04
base supplies GCC, GTK 4.14.x, Granite 7.4, GtkSourceView 5.12, GLib/GIO,
Pango/HarfBuzz, Cairo, Fontconfig, xkbcommon, PNG/JPEG, EGL/Mesa,
`gsettings-desktop-schemas` and `librsvg2-common`. GraniteTimePicker reads the
installed `org.gnome.desktop.interface` schema, including under headless
Weston. The gdk-pixbuf SVG loader lets GTK render the SVG icon themes behind
`standard_icon`, as desktop installations do. The SDK
installs elementary's icon theme and stylesheet 8.0.0, pinned to commit
`9c713d0f4c35f80a783e5fa6845a39d977c7140c`; upstream source and GPL notices
remain in `/opt/elementary-stylesheet`. GTK API availability is capped at 4.14.
The independent output trees are `build/linux-wayland/` and
`build/linux-elementary/`; each contains `src/vision`.

The **Linux GTK4, Wayland** F5 profile uses
`scripts/linux/wayland/debug-pipe.sh` and requires a host Wayland compositor.
It forwards the Wayland socket and available session/system D-Bus sockets,
with no X11 socket or Xauthority mount. **Elementary OS, VM** builds the
elementary toolkit and deploys to `ssh echo`; no local elementary F5 profile
exists. The VM follows the installed theme and Granite color preference.
Debugging retains address/undefined-behavior checks and disables only the
ptrace-incompatible exit-time leak scan.

A real headless Weston compositor provides unattended runtime checks:

```bash
docker run --rm -u "$(id -u):$(id -g)" -v "$PWD:$PWD" -w "$PWD" \
  native-wayland-sdk:24.04 bash scripts/linux/wayland/headless-session.sh \
  ctest --test-dir build/linux-elementary --output-on-failure
```

Use `build/linux-wayland` for the generic selection. Weston uses its headless
Pixman backend, not Xwayland. This verifies adapter behavior, not a Pantheon
visual/accessibility or portal-dialog acceptance pass. The focused
`native_wayland_runtime_tests` checks native widget types, silent setters,
validated edits, source synchronization, lazy million-row tables and recreation.

Wayland intentionally leaves top-level placement to the compositor. Monitor
work areas use the advertised monitor geometry; no global pointer position or
relative-motion protocol is claimed by this adapter. Drag capture is granted
only while a button is held and relies on the implicit press grab that GTK and
the compositor keep until release. Native cursor shapes remain available.

### elementary OS VM debugging

Select **Elementary OS, VM** in VS Code and press F5. The pre-launch task
builds `docker-elementary`, then `scripts/linux/elementary-vm/deploy.sh`
copies Vision, all retro-terminal assets and a private GtkSourceView runtime
to `echo:/home/tomaz/Projects/native/run`. The debug pipe runs the VM's GDB
through SSH with its existing Wayland and D-Bus session, Cairo rendering,
and the installed desktop theme. It keeps stdout reserved for GDB/MI.
`ELEMENTARY_VM_HOST` overrides the default SSH alias `echo`; the remote
user/path remains `tomaz`. The VM must have GDB, rsync and an active Wayland
login session at `wayland-0`. See the elementary VM runtime note for observed
desktop test limits. For deployment without debugging, build the target and
run `scripts/linux/elementary-vm/deploy.sh` directly.


Haiku date/time pickers use the SDK's `private/shared/DateTimeEdit.h` and
`libshared` with `localestub`. Their dependency is private to the platform
adapter, just like its existing ColumnListView integration; public headers
remain portable. No additional runtime service or custom calendar is added.

Vision embeds its checked-in navigation PNG bytes from
`src/assets/navigation/icons.inc`. Regeneration is an optional asset-authoring
step documented beside those assets; production builds add no font or SVG
runtime dependency.


## Check book examples and documentation links

The application book keeps complete programs in Markdown rather than a second
examples source tree. Check local links and heading targets using Python 3:

```bash
python3 scripts/docs/check.py
```

Extract complete C++ programs and a chapter/line manifest under `build/`, or
syntax-check them with the documented GCC SDK. The checker uses warnings as
errors and never includes private backend headers:

```bash
docker run --rm -v "$PWD:/workspace" -w /workspace \
  wischner/gcc-x86_64-linux-sdl:latest \
  python3 scripts/docs/check.py --syntax-check
```

`--extract build/doc-check/current` extracts without compiling. Generated
sources are not new executable targets. Syntax checks establish public API
compatibility, not interactive behavior; use the chapter's interaction steps
and the relevant runtime fixture for that evidence. These checks also cover
links from AI skills and agent-role instructions to their maintained lessons.


## Resource compiler

`tools/CMakeLists.txt` adds `tools/rc/`. Target `native_rc` links `native` and
produces `build/<backend>/tools/rc/rc`. It has a console `main`; it does not
start a Native application or require a display. Normal Docker targets build
it alongside Vision. A hosted GCC SDK can compile a pack for every target:

```bash
cmake -S . -B build/cmake
cmake --build build/cmake --target docker-x11

docker run --rm -u "$(id -u):$(id -g)" \
  -v "$PWD:$PWD" -w "$PWD" wischner/gcc-x86_64-linux-x11 \
  build/linux-x11/tools/rc/rc tests/data/resources/manifest.json \
  -o build/example.resources --cpp build/example_resources.cpp

docker run --rm -u "$(id -u):$(id -g)" \
  -v "$PWD:$PWD" -w "$PWD" wischner/gcc-x86_64-linux-x11 \
  ctest --test-dir build/linux-x11 --output-on-failure \
  -R '^(native_resources_.*|native_rc_.*)$'
```

The example fixture contains text assets so compilation and round trips need
no codec or GUI initialization. Applications can use PNGs with type `icon`.
See [Resource packs](RESOURCES.md) for the manifest, format and selection
contract. `.vscode/tasks.json` exposes **Build Resource Compiler (Docker X11)**
through the same backend target; UI launch profiles remain attached to Vision.

Cross-built `rc.exe`/Haiku tools run on their target, not inside a Linux build
step. Use a hosted compiler to produce the platform-independent pack or C++
source before cross-compilation. The embedding CMake test is therefore enabled
only when `CMAKE_CROSSCOMPILING` is false. Its custom command lists the manifest
and each input asset as dependencies; changing either rebuilds the pack.

`vision --new-features` opens the interactive recent-feature acceptance window;
`--features-smoke` adds automated checks and closes it. Its CTest uses the
existing backend session and GEM proxy runner. See the
[walkthrough](../programming-native/22-TOOLBARS-AND-PROPERTIES.md#new-feature-acceptance-window).


### Window Maker SDK lifetime and file-filter repair

`docker-wmaker-sdk` builds `native-wmaker-sdk:1` from the digest-pinned
published WINGs SDK in `scripts/linux/wmaker/Dockerfile`. The small
`wings-lifetimes.patch` releases Pango layouts, contexts, descriptions and
patterns, text-widget graphics/pixmap/color/margin resources, and browser
column arrays. It rebuilds only the shared WINGs library; existing native
widgets, toolchain and Xephyr/debug helpers remain available. The image retains
the upstream source and its licenses. Native also frees each modal file panel
through WINGs' own teardown API.

`docker-wmaker` depends on this SDK target for the default image. F5 and
`toolkit-session-run.sh wmaker` use the same image. An explicitly customized
`DOCKER_IMAGE_WMAKER` remains supported; equivalent SDK fixes are then the
caller's responsibility. The older default cache value migrates automatically.
The existing narrow font-cache LSan suppressions are unchanged: the native-only
allocation fixture still reports Xft/Fontconfig shutdown retention without them.

The WINGs image also applies `wings-file-filters.patch`: its native file panels
match all supplied alternatives in open and save modes, refreshing cached root
rows before presentation. Rebuild through `docker-wmaker` after SDK changes.

### OPEN LOOK SDK control repairs

`native-openlook-sdk:3` applies the menu-spacing, button-caption and
text-scroll-bounds patches in `scripts/linux/openlook/`. The button patch
changes XView command buttons to call `olgx_draw_button_aligned()` with
`OLGX_ALIGN_CENTER` on both axes, matching Native theme buttons. The legacy
OLGX renderer is unchanged; menu rows and menu-mark
buttons retain their alignment. Text scrolling stays within native string and
font bounds when file-chooser fields narrow. The SDK-only
`native_openlook_allocation_tests_4` regression shrinks and regrows a field.
Rebuild through `docker-openlook`, then restart sessions so XView and OLGX
load together. Controls retain native XView rendering and input.

Existing control trees using `native-openlook-sdk:1` or `:2` migrate to SDK 3;
the OPEN LOOK F5 launch uses SDK 3, matching builds and standalone runs.

## UAT phase

[User acceptance testing](../../uat/README.md) follows Docker/remote builds
and automated regression checks. `vision_table_uat_tests` checks every sample
column/direction, group membership, all million virtual IDs, and sorted search
ranks without starting a desktop. It does not replace the eight interactive
[table scenarios](../../uat/TABLES.md). `vision --uat-tables` opens their window;
`scripts/uat/run.py --check` validates IDs and `--backend <id>` creates a
revision-stamped NOT RUN checklist under `build/uat/`.

`python3 scripts/docs/check.py` includes UAT scenario ID validation.

[File-dialog UAT](../../uat/FILE-DIALOGS.md) uses `vision --uat-files <directory>`
and complements the original table scenarios. The full catalogue covers every
Architecture section through Vision's existing windows plus
`vision --uat-workbench`, which presents public features with no other window.
Each scenario declares its applicable backends in a `Backends:` line; the
registry of backend IDs, desktops and launch profiles is in the
[UAT README](../../uat/README.md). `run.py --list` reports per-backend counts
and `--area` restricts a checklist. Automated results are retained
in the [file-dialog audit](../../uat/runs/2026-11-28-file-dialogs.md).

### Repository housekeeping

Generated documentation programs and check logs belong under root `build/`.
Python bytecode caches are ignored and must not be committed. The Windows
runtime/debugger path is the native VM workflow; Wine is used only by the SDK
metadata generator, not by a separate application debugger launcher. X11 and
SDL2 file choosers use their own in-process browsers and compile no external
Zenity/KDialog chooser adapter.

### Configuration without a window toolkit

The standalone CMake project `scripts/cmake/configuration/` builds
`native_configuration` from the same typed settings and OS adapter sources as
Native. Configure it inside the selected Docker SDK (or the documented remote
Apple toolchain) with its normal toolchain flags and a root `build/` output
folder. Link `native_configuration` and include `<native/configuration.h>`.
Full GUI consumers continue to link `native`.

Ship any `configuration_options::defaults_file` beside the program and resolve
its installed path at runtime. It uses Native text settings on every target;
user and machine overrides still use the platform's native format and location.
See [configuration](CONFIGURATION.md) for scopes and precedence.
