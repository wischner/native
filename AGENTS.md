# AGENTS.md

The working project brief for contributors and coding agents, and the map of
every maintained Markdown document in this repository. It describes how the
library is structured, how builds must be handled, what quality bar is
expected, and which documents a code change obliges you to refresh.

## Read this first

**Every code change must leave the affected documents refreshed in the same
commit.** Documentation in this project describes the code as it exists now —
not a roadmap, not a wish list. A commit that changes behavior and leaves the
matching chapter, standard, note, or matrix stale is an incomplete commit.
See [Refresh obligations](#refresh-obligations) for the concrete mapping.

The two normative standards outrank everything else:

| Document | Why |
| --- | --- |
| [docs/standards/ARCHITECTURE.md](docs/standards/ARCHITECTURE.md) | The architectural requirements. 21 numbered sections; the book chapters expand them one by one. |
| [docs/standards/CPP-CODING-STYLE.md](docs/standards/CPP-CODING-STYLE.md) | Mandatory C++ style: directory structure, naming, header/implementation split, file headers, function documentation, build and test rules. |

---

# Part 1 — Project rules

## Project intent

- `native` is a modern C++ UI library.
- The public surface must feel like pure C++, not like a wrapper around native APIs.
- Platform-specific and toolkit-specific code must stay behind the public interface.
- The library should remain small, readable, educational, and easy to reason about.

## Architecture

The library implementation is organized into three layers:

1. Core C++ layer
   - Located in `lib/native/`
   - Shared across all targets
   - Contains portable logic such as geometry, events, windows, app flow, and graphics abstractions

2. Platform layer
   - Located in `lib/native/platforms/`
   - Handles operating-system-specific integration
   - Examples: Windows, Linux, Haiku, macOS

3. Toolkit layer
   - Located in `lib/native/toolkits/`
   - Used when a platform needs a separate windowing or rendering backend
   - Examples on Linux: `x11`, `sdl2`, `openmotif`

The `src/` directory contains the `vision` application. It is a consumer of
the public library API and must not contain private library implementation.
Tests live in `tests/`, and developer automation in `scripts/`.
Command-line developer tools live in `tools/`; `tools/rc/` compiles JSON
resource manifests using the public `native::resources` reader/writer.

Library-owned path manipulation, traversal, metadata, and file publication
use the C++20 `std::filesystem` library; file contents use standard C++
streams. Do not add direct POSIX or C filesystem calls, shell command
construction, or OS-specific helpers for work covered by those facilities.
Public values that identify filesystem entries use
`std::filesystem::path`; filename patterns, extensions, and labels remain
text.
Descriptor, process, signal, and terminal operations use POSIX interfaces.
Native UI, standard-panel, system-icon, and known-folder APIs remain isolated
and allowed in their platform or toolkit layer where the C++ standard library
has no equivalent.

## Public interface rules

- The public API is exposed through `include/native.h`.
- `include/native.h` must remain pure C++.
- Do not expose native OS handles, toolkit types, or platform headers in the public API.
- User-facing classes must not contain platform-specific implementation details.
- Prefer clear, modern, lowercase API naming consistent with the current codebase.

## Native state and bindings

- Every created `wnd` owns one opaque internal peer. Per-window backend state,
  including graphics caches, is stored by that peer and never in the public
  class definition.
- Use `native::bindings` only where a native callback or resource identifier
  must recover its library object. Keep those callback-facing bindings in
  toolkit or platform `globals.*` files inside the relevant namespace.
- Object-to-state compatibility names use the stateless internal
  `detail::peer_bindings`; do not add another process-wide bidirectional map
  for a new window/control state type.

## Build system rules

- The build system entry point is `CMakeLists.txt`.
- CMake toolchain files live in `scripts/cmake/`, together with
  `native-program-icon.cmake`. Its `native_add_program_icon(<target> <png>)`
  generates a GEMix desktop program icon with the SDK's `resgen` and does
  nothing on other backends.
- Developer automation lives in purpose-specific directories under
  `scripts/`, such as `scripts/linux/`, `scripts/windows/`, and
  `scripts/macos/remote/`.
- Do not add a new top-level `Makefile` for normal project orchestration.
- Builds use the Docker-backed CMake targets. macOS is the documented
  exception: use `scripts/macos/remote/build.sh` for CMake/AppleClang with the
  Apple SDK on the configured remote Mac; validate shared C++ with GCC/Docker
  first. Do not substitute an ad hoc host build.
- The purpose of Docker is to make backend builds reproducible and independent of host package drift.
- Docker CMake targets use `scripts/cmake/docker-build.cmake` to lock each
  backend directory across configuration and compilation. Keep F5 and terminal
  builds on this shared path so overlapping builds cannot replace live outputs.

Tag releases use `.github/workflows/release-sdk.yml`: numeric
`vMAJOR.MINOR.PATCH` tags produce one SDK per backend/architecture, including
both GEM transports and an Intel x86_64 macOS package. This
workflow also accepts manual dispatch: an optional existing numeric `tag`
builds and publishes that tag; leaving it blank builds the selected branch,
labels packages `v0.0.0`, uploads artifacts and skips release publication.
All build jobs use the same resolved source commit. The
release workflow builds macOS on GitHub macOS runners with AppleClang and
the Apple SDK; local development continues to use the remote Mac workflow.
`NATIVE_BUILD_SDK=ON` requires Release, `NATIVE_SDK_VERSION` and
`NATIVE_SDK_ID`, omits Vision/tools/runtime tests, and builds the link-only
`native_sdk_probe` and `native_sdk_package` targets. Packaging code lives in
`scripts/release/`; archives/checksums go in `build/release/`. Public headers,
Native and dependency libraries, a relocatable CMake package and notices are
included; OS runtimes and desktop services remain target prerequisites.
F5 configure tasks explicitly reset SDK mode to OFF.

The macOS remote build checks Apple Command Line Tools and CMake before
source synchronization, including `~/Applications/CMake.app` in its search
path. CMake probes `std::jthread`/`std::stop_token` and enables libc++
`-fexperimental-library` on Apple SDKs only when required.

### Wayland and elementary backend rules

- Shared GTK 4.14/GDK Wayland integration lives in `lib/native/toolkits/wayland/`;
  Granite 7 C-interface specialization lives in `lib/native/toolkits/elementary/`.
- Both are C++ adapters. Do not add Vala code or X11 fallback paths.
- Use GTK/Granite native widgets where their semantics match the public API.
  Cairo/Pango serve custom drawing; keep all native types private.
- `docker-wayland` and `docker-elementary` depend on `docker-wayland-sdk`, which
  builds `native-wayland-sdk:24.04` from `scripts/linux/wayland/Dockerfile`.
  The image pins elementary OS 8's stylesheet, installs
  `gsettings-desktop-schemas` for GraniteTimePicker and `librsvg2-common` for
  SVG icon-theme artwork, and uses GTK 4.14 API limits.
- Keep separate `build/linux-wayland/` and `build/linux-elementary/` trees.
  F5 forwards the compositor's Wayland socket through
  `scripts/linux/wayland/debug-pipe.sh`; unattended tests use the headless Weston
  helper beside it. Neither path starts X nor mounts its socket.

### Docker targets

The top-level CMake project provides:

- `docker-wayland` (GTK 4.14, GDK Wayland only)
- `docker-elementary` (GTK 4.14 + Granite 7 C interface)
- `docker-wayland-sdk` (builds the shared local SDK image)
- `docker-win-sdk` (builds the pinned GNU/WinUI SDK image)
- `docker-openlook-sdk` (builds XView with desktop menu separator spacing)
- `docker-wmaker-sdk` (builds the WINGs SDK with resource-lifetime fixes)
- `docker-x11`
- `docker-gemix`
- `docker-gemix-gemd` (same GEMix image, serialized libgem transport)
- `docker-sdl2`
- `docker-openmotif`
- `docker-openlook`
- `docker-wmaker`
- `docker-win`
- `docker-haiku`

These targets use the following Docker images:

- GTK Wayland/elementary SDK: `native-wayland-sdk:24.04` (built locally by `docker-wayland-sdk`)
- X11: `wischner/gcc-x86_64-linux-x11`
- GEMix: `wischner/gcc-x86_64-gemix:latest`
- SDL2: `wischner/gcc-x86_64-linux-sdl`
- OpenMotif: `wischner/gcc-x86_64-linux-motif`
- OPEN LOOK: `native-openlook-sdk:3`
- Window Maker: `native-wmaker-sdk:1`
- Windows MinGW-w64/WinUI: `native-windows-winui-sdk:24.04` (built locally by `docker-win-sdk`)
- Haiku cross toolchain: `wischner/gcc-x86_64-haiku`

Complete application menus require the matching libgem/gemd pair in SDK
`1.5.1` or later (private protocol 3, up to 256 objects and strings). Pull the
updated image, rebuild consumers and restart gemd and its clients together;
protocol-2 clients cannot use the new server. Native reports nonpositive
menu installation results and preserves the preceding menu on rejection.

GEM image drawing uses the SDK's 32-bit BGRA presenter without automatic
dithering. Keep Native's RGBA composition and overlay state in the window peer.
The gemd adapter uses `gem_overlay_*`; direct GEM uses the exported Rasta
presenter and AES topology hook, exported by Native's CMake link interface.
Retain the VDI path for monochrome windows and allocate an overlay lazily for
images requiring colour, grayscale or partial alpha. Both transports must
preserve clipping, paint order and native-window occlusion. The two portable
image transformations are `img >> resize(...) >> dither()`; keep them eager,
left-to-right and independent of presentation.

GEM AES windows have no icons. The GEMix desktop draws
`icons/<executable stem>.rsc` from the GEM resource search path. When the
main window's icon is applied, Native writes that file if it is missing:
under `$GEM_RESOURCE_DIR/icons`, or else `$XDG_DATA_HOME/gem/icons`. It never
replaces a file and ignores failures. Keep the encoder byte-compatible with
`resgen`; `native_gemix_program_icon_tests` checks that.

SDK `1.5.2` uses a plain one-pixel compact window frame, allowing status
strips to meet the bottom border without a gutter or extra corner strokes.
Existing development installations must pull the updated image and rebuild.

Both GEMix build targets use the published `wischner/gcc-x86_64-gemix:latest`
image. SDK `1.7.0` contains GEM revision
`432364e8f9ddf6760290dbedd8478447f58745a8`: headers and Rasta-backend
libraries in `/usr/local` with `gemix-*` pkg-config files, plus `gemd`,
`resgen`, the GEM resources, and the recorded revision in
`/opt/gemix/share/metadata/gem.version`. Docker pulls the image on first use;
no local SDK image build and no sibling GEM checkout is needed.
The **GEM, Rasta@SDL2** F5 profile runs the image-provided Rasta SDL2 viewer,
gemd and GDB together in Docker; no local GEMix profile or host Rasta
checkout is used. Keep its 32-bit viewer non-inverted so AES chrome and
Native drawing share white paper and black ink. Closing the viewer must
terminate the owned debugger/server/inferior session even with MI stdin open.

The expected workflow is:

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

`docker-amiga-check` is a separate runtime qualification target, not a library
backend. It uses the pinned `wischner/gcc-m68k-amiga` image recorded in CMake,
`scripts/cmake/toolchain-amiga.cmake` and `build/amiga-toolchain/`. Both C++20
threading and filesystem checks currently fail; no Amiga Vision binary or F5
launch configuration exists. The VS Code task exposes the same diagnostic.

### Build directories

- `build/cmake/` is the host-side CMake control tree.
- `build/linux-x11/` is the Docker-produced X11 build tree.
- `build/linux-gemix/` is the Docker-produced GEMix build tree.
- `build/linux-gemix-gemd/` is the separate libgem/gemd GEMix build tree.
- `build/linux-sdl2/` is the Docker-produced SDL2 build tree.
- `build/linux-openmotif/` is the Docker-produced OpenMotif build tree.
- `build/linux-openlook/` is the Docker-produced OPEN LOOK build tree.
- `build/linux-wmaker/` is the Docker-produced Window Maker build tree.
- `build/windows-mingw-w64/` is the Docker-produced Windows MinGW-w64 build tree.
- `build/haiku/` is the Docker-produced Haiku build tree.

Do not collapse multiple platform or toolkit builds into the same CMake build directory.

## Linux backend rules

### elementary OS VM

- Keep **Elementary OS, VM** as the only elementary F5 profile; the generic
  **Linux GTK4, Wayland** Docker profile remains independent.
- **Elementary OS, VM** F5 builds `docker-elementary`, deploys Vision, its
  complete retro-terminal assets and private GtkSourceView runtime to
  `echo:/home/tomaz/Projects/native/run`, then runs GDB over SSH in the
  existing Wayland desktop. Scripts live in `scripts/linux/elementary-vm/`.
- Keep GDB/MI stdout clean. Do not force a Docker stylesheet on the native
  desktop or forward X. `ELEMENTARY_VM_HOST` can override the SSH alias.

### X11 backend

- Files under `lib/native/toolkits/x11/` are for Xlib, Xt, and Athena code.
- Use Athena widgets for standard controls and menus instead of emulating
  their painting and input behavior with custom Xlib windows.
- Do not include Motif headers in the X11 backend.
- If a file only needs Xlib/Xutil/XRandR types, include only the matching X11
  headers.
- The Docker X11 image must provide Xt and Athena, and must compile the X11
  backend without OpenMotif installed.
- The X11 F5 profile runs Docker GDB through `scripts/linux/x11/run-twm.sh`
  in a dedicated monochrome Xephyr/TWM display, never directly on the host
  desktop. The session's tools come from the X11 image, and it is scaled to
  the host `Xft.dpi`. Keep GDB/MI stdout clean and other backend profiles independent.

### OPEN LOOK backend

- `scripts/linux/openlook/button-caption.patch` routes ordinary XView buttons
  through `olgx_draw_button_aligned()` with `OLGX_ALIGN_CENTER` on both axes.
  Native theme buttons use the same API; menu rows retain their alignment.
  Deploy matching XView and OLGX libraries together through the SDK target.

- The SDK applies `scripts/linux/openlook/text-scroll-bounds.patch` to bound
  native scrolling in narrow text fields, including file choosers.

- Build with `docker-openlook`. F5 and standalone execution use the
  `native-openlook-sdk:3` image and its `openlook-xephyr`
  helper, which supplies Xephyr and olwm. No Tribblix VM is required.
- `docker-openlook` depends on `docker-openlook-sdk`, which builds the pinned
  SDK 1.7.0 base plus `scripts/linux/openlook/menu-spacing.patch`. Blank inactive
  popup items occupy half an OLGX button, matching olwm. SDK 1.7.0 contains
  OpenLook revision `ae905ff0ac711ffa2597107a89a768a58aa39830`. Keep builds,
  F5 and standalone launches on this SDK. CMake migrates the stock `latest`,
  `1.4.0` and local SDK `:1`/`:2` defaults while preserving custom image
  selections. Rebuild consumers and restart sessions
  after upgrading so XView and olwm come from the same image.
- Keep GDB/MI stdout clean and use `scripts/linux/docker-debug.sh` for F5,
  or `scripts/linux/toolkit-session-run.sh openlook` for standalone runs.

### Window Maker backend

- The SDK also applies `scripts/linux/wmaker/wings-file-filters.patch` so
  native open/save panels evaluate every configured filename alternative.

- `docker-wmaker` first builds `native-wmaker-sdk:1` through
  `docker-wmaker-sdk`. The Dockerfile and pinned-source lifetime/filter patches live in
  `scripts/linux/wmaker/`; builds, F5 and standalone sessions use that image.
  Keep the narrow WINGs allocation suppressions unchanged unless their
  underlying native-only fixture proves they are no longer needed.

- Build with `docker-wmaker`. F5 and standalone execution use
  `native-wmaker-sdk:1` and its
  `window-maker-xephyr` helper for Xephyr and Window Maker.
- Use `scripts/linux/docker-debug.sh` for F5 and
  `scripts/linux/toolkit-session-run.sh wmaker` for standalone execution.

### SDL2 backend

- Files under `lib/native/toolkits/sdl2/` are for SDL2 code only.
- `SDL2_ttf` is optional.
- If `SDL2_ttf` is not found, text drawing must degrade gracefully instead of breaking the build.
- SDL2 paint flow must render at frame boundaries, not present once per primitive.
- Avoid repaint backlogs and laggy input paths; invalidation should be efficient.
- Default SDL2 windows should open in a reachable on-screen position.

### OpenMotif backend

- F5 uses **Linux Motif/CDE, Xephyr**, `docker-openmotif`, and
  `wischner/gcc-x86_64-linux-motif:latest` with `cde-xephyr`.
  Standalone runs use `scripts/linux/toolkit-session-run.sh openmotif`.
  CDE services run as container root on Docker’s isolated network;
  no Tribblix CDE VM is required. Keep GDB/MI stdout clean.

- Files under `lib/native/toolkits/openmotif/` are for Motif/Xt integration only.
- Keep Motif and Xt types out of `include/native.h`.
- Use widget or resource colors when available, so Motif environments such as CDE can provide the default look.
- If resource lookup fails, fall back to explicit defaults:
  - paper = white
  - ink = black
- Keep the X11/Athena backend independent from Motif headers and libraries.

## Windows backend rules

- `docker-win` builds its local GNU/WinUI SDK first. The pinned Windows App
  SDK 1.8 metadata and C++/WinRT projections compile with GCC 13; Wine runs
  the SDK metadata generator only. Vision runs natively in Windows. Settings
  navigation uses a genuine WinUI NavigationView in a XAML island, with all
  SDK types private. Deploy its bootstrap DLL beside the executable and
  install Windows App Runtime 1.8 (x64) in the guest.
- Files under `lib/native/platforms/windows/` are for Win32 integration only.
- The **Windows 11, VM** F5 profile reaches `ssh whiskey` and runs
  `vision.exe` natively in the Windows VM through the
  `scripts/windows/vm/` deployment and interactive-desktop debug scripts,
  not Wine. The Docker MinGW build remains the build source. F5 retains full
  symbols locally, stages a smaller executable under `build/windows-vm/`,
  transfers changed files, and caches loaded VM DLLs there for GDB.
- Keep Win32 handle types and message-loop details out of `include/native.h`.
- Mouse press/release/move/wheel events must map to the same `native` semantics used by Linux backends.
- `painter` behavior must match Linux stable backends:
  - press starts stroke
  - move extends stroke
  - release ends stroke
  - wheel clears strokes

## Haiku backend rules

- **Haiku, VM** uses `ssh hotel` for readiness checks, directory preparation,
  deployment and GDB transport. The libvirt domain remains `Haiku`.

- Files under `lib/native/platforms/haiku/` are for Haiku API integration only.
- Keep `BApplication`, `BWindow`, and `BView` usage behind the platform layer.
- Mouse press/release/move/wheel and paint invalidation flow must match Linux stable backends.
- `painter` behavior must match Linux stable backends:
  - press starts stroke
  - move extends stroke
  - release ends stroke
  - wheel clears strokes

- Optional Haiku GLSL uses dynamically loaded Mesa OSMesa, with native views
  unchanged. The verified Mesa 22.0.5 runtime uses GALLIUM_DRIVER=softpipe;
  its llvmpipe JIT is rejected before drawing. Keep driver selection in test,
  debug and deployment environments, never mutate it inside the library.
- Haiku image context nesting owns its predecessor state and leaves in binding
  order. Foreign Mesa bindings are rejected unchanged before activation.

## Vision program

- Keep the complete `src/assets/retro-terminal/` payload beside deployed Vision.
  Its asset README records provenance, licenses and port limits.

- `vision --uat-files <directory>` opens the file-dialog acceptance fixture;
  it reports selected paths without opening or writing file contents.
- `vision --uat-workbench` presents public features no other Vision window
  covers (password entry, tab strip, standard icons, image filters,
  persistent configuration, screens, drag capture, icon text). Every public
  feature must stay reachable from a Vision entry point named by a UAT scenario.

- `vision` is the UI application built by the repository.
- `vision --collections` opens the collection window at startup (UAT-COL).
- `vision --new-features` is the recent-feature acceptance window;
  `--features-smoke` runs its CTest checks and exits. Keep its existing
  `retro-terminal/` font payload beside the executable.
- `native_rc` is the developer-tool CMake target, producing
  `build/<backend>/tools/rc/rc` (or `rc.exe`). Normal backend builds include
  it. Run hosted tools inside their SDK; cross-built tools run on their target.
- Its source lives in `src/` and it links against `native` through the public API.
- VS Code launch configurations should point to `vision` for each active backend.
- Educational programs belong in
  [docs/manuals/PROGRAMMING-NATIVE.md](docs/manuals/PROGRAMMING-NATIVE.md) and
  its chapter files, not in a separate examples source tree.

## Quality bar

- Prefer small, explicit, maintainable code over clever code.
- Match the style and architecture already present in the project.
- Fix root causes, not just symptoms.
- Keep toolkit and platform code isolated to their own directories.
- Do not let backend-specific hacks leak into the public API.
- When adding fallback behavior, make it explicit and predictable.

---

# Part 2 — Documentation map

## Top level

| Document | Contents |
| --- | --- |
| [scripts/docs/check.py](scripts/docs/check.py) | Local Markdown link/heading validation and complete-book-program extraction/GCC syntax checks inside the SDK. |
| [docs/README.md](docs/README.md) | Documentation entry point for the books, standards, notes, skills, agents, and AI generation guide. |
| [README.md](README.md) | Project pitch, feature summary, backend list, dependency list per backend, Docker-backed and remote macOS build commands, build output layout, and links into the two manuals. The public front door. |
| [AGENTS.md](AGENTS.md) | This file: project rules, documentation map, and refresh obligations. |
| [docs/ADJUST.md](docs/ADJUST.md) | Dated standards review, completed non-Amiga repairs and verification, SDK exceptions, and excluded Amiga runtime blockers. A review record, not a new standard. |

## User acceptance testing — `docs/uat/`

| Document | Contents |
| --- | --- |
| [UAT phase](docs/uat/README.md) | Final testing phase, backend registry, scenario catalogue, desktop evidence and result retention. |
| [Application and windows](docs/uat/APPLICATION.md) | Startup, menus/accelerators, modeless/modal windows, geometry, icons, close/shutdown, screens and scaling. |
| [Basic controls](docs/uat/CONTROLS.md) | Buttons, checks, radios, lists, validation, password entry, tab traversal and derived controls. |
| [Layout managers](docs/uat/LAYOUT.md) | Grid tracks, nested grids and absolute/grid switching. |
| [Graphics](docs/uat/GRAPHICS.md) | Painting, theme samples, PNG/JPEG I/O, fonts, standard icons, resize/dither and monochrome composition. |
| [Clipboard](docs/uat/CLIPBOARD.md) | Text and image exchange inside Vision and with other applications. |
| [Collections](docs/uat/COLLECTIONS.md) | Accordion, icon view and tree view interaction and scrolling. |
| [Source editing](docs/uat/CODE-EDIT.md) | Styles, markers, editing, completion and large documents. |
| [Split views and tabs](docs/uat/SPLIT-TABS.md) | Splitter limits, four-edge tab views and non-client tab strips. |
| [Input and chrome](docs/uat/INPUT-CHROME.md) | Combos, list boxes, folder/message dialogs, rulers, status bars and hosted toolbar controls. |
| [Settings and pickers](docs/uat/SETTINGS-PICKERS.md) | Settings navigation and date/time picker rules. |
| [Properties and toolbars](docs/uat/PROPERTIES-TOOLBARS.md) | Property kinds, custom drop-downs, edge toolbars and icon sizes. |
| [Canvases and pointer](docs/uat/SURFACES.md) | Text composition, click counts, drag/relative capture, hover hiding and scrolling. |
| [Background services](docs/uat/SERVICES.md) | Physical keys, workers, PCM tone, child processes and shutdown. |
| [Image shaders](docs/uat/SHADERS.md) | Portable effects, animation, GLSL terminal and explicit unavailability. |
| [Persistence](docs/uat/PERSISTENCE.md) | Persistent configuration, concurrent writers and resource profile selection. |
| [Files and folders](docs/uat/FILE-DIALOGS.md) | Six scenarios for compound masks, groups, open/save/folder selection, overwrite and native presentation. |
| [File-dialog audit](docs/uat/runs/2026-11-28-file-dialogs.md) | Per-backend implementation, fixes, build/runtime evidence and manual limits. |
| [Tables](docs/uat/TABLES.md) | Eight scenarios for both Vision tables: headers, sorting, resizing, groups, scrolling, reordering, stable IDs and close/reopen. |
| [Second table retest](docs/uat/runs/2026-11-28-retest.md) | Remaining Mac/Haiku table and header failures, revised fixes and native regression evidence. |
| [UAT issues](docs/uat/ISSUES.md) | Original defects mapped to scenarios, implementation and acceptance status. |
| [Implementation checks](docs/uat/runs/2026-11-28-implementation.md) | Build/runtime evidence, assisted OPEN LOOK observations and remaining manual UAT scope. |
| [Initial report](docs/uat/runs/2026-11-28-reported.md) | Preserved user findings, including Elementary OS as the clarified AWESOME profile. |
| [Collection close and message box report](docs/uat/runs/2026-12-04-reported.md) | Original OPEN LOOK collection/Settings Quit and macOS three-button freeze reports, with links to later fixes. |
| [Picker close fix](docs/uat/runs/2026-12-07-pickers-close.md) | OPEN LOOK calendar/time-step/close reproduction, focus-indicator and combo-menu lifetime fixes, session regression evidence and pending manual acceptance. |
| [UAT runner](scripts/uat/run.py) | Registry validation and fresh NOT RUN checklists in `build/uat/`. |

Refresh affected scenarios and issue entries with UI behavior changes. Add
future areas to the catalogue without renumbering existing IDs. Record real
manual outcomes separately from build and automated regression evidence.

## Standards — `docs/standards/`

Normative. Short, rule-shaped, and authoritative when a book chapter and a
standard appear to disagree.

| Document | Contents |
| --- | --- |
| [ARCHITECTURE.md](docs/standards/ARCHITECTURE.md) | Sections 1–21: code structure, native bindings, signals, setters/getters, windows, painting, custom drawing, application, screens, fonts, clipboard, text editing, advanced tables, source editing, classic trees, split views and tabs, filesystem resources/input controls/standard dialogs/non-client chrome, structural containers, paintable child surfaces, background delivery/audio/child ownership, and portable programmable image shaders. |
| [CPP-CODING-STYLE.md](docs/standards/CPP-CODING-STYLE.md) | Sections 1–9: project directory structure, naming conventions, header and implementation separation, file header block, function documentation, general coding rules, build rules, documentation rules, and tests. |

## The Book of Native — `docs/manuals/book-of-native/`

Explains *how the library is built and why*. It is the detailed companion to
the architectural standards: most chapters name the Architecture section they
expand. Index: [docs/manuals/BOOK-OF-NATIVE.md](docs/manuals/BOOK-OF-NATIVE.md)
— current scope, runtime-tested backend list, and the maintained chapter table of
contents.

| Chapter | Contents |
| --- | --- |
| [GETTING-STARTED.md](docs/manuals/book-of-native/GETTING-STARTED.md) | Build the project, run `vision`, and understand the output layout. |
| [BUILD-SYSTEM.md](docs/manuals/book-of-native/BUILD-SYSTEM.md) | How top-level CMake and the Docker-backed backend targets are organized. |
| [PATTERNS-LAYERING.md](docs/manuals/book-of-native/PATTERNS-LAYERING.md) | Public API boundaries, the three implementation layers, and native handle/object mappings. Expands Architecture 1–2. |
| [PATTERNS-GEOMETRY.md](docs/manuals/book-of-native/PATTERNS-GEOMETRY.md) | Shared value types used by geometry, windows, graphics, and events. |
| [PATTERNS-SIGNALS.md](docs/manuals/book-of-native/PATTERNS-SIGNALS.md) | Public event contracts, connection lifetimes, synchronous dispatch. Expands Architecture 3. |
| [PATTERNS-PROPERTIES.md](docs/manuals/book-of-native/PATTERNS-PROPERTIES.md) | Setter/getter naming, portable caches, native-originated updates. Expands Architecture 4. |
| [PATTERNS-WINDOWS.md](docs/manuals/book-of-native/PATTERNS-WINDOWS.md) | Window state, hierarchy, lifecycle, layout, backend obligations. Expands Architecture 5. |
| [PATTERNS-PAINTING.md](docs/manuals/book-of-native/PATTERNS-PAINTING.md) | Graphics contexts, paint-event lifetimes, clipping, invalidation. Expands Architecture 6. |
| [PATTERNS-THEME.md](docs/manuals/book-of-native/PATTERNS-THEME.md) | Native theme primitives, semantic control states, portable fallbacks. Expands Architecture 7. |
| [DRAWING-PRIMITIVES.md](docs/manuals/book-of-native/DRAWING-PRIMITIVES.md) | Application-facing reference for window and image graphics, eager resize/dither chains, PNG/JPEG I/O, text measurement, and themed control drawing. |
| [PATTERNS-APPLICATION.md](docs/manuals/book-of-native/PATTERNS-APPLICATION.md) | Portable startup through `program()`, `app::run()`, and backend launchers. Expands Architecture 8. |
| [PATTERNS-SCREENS.md](docs/manuals/book-of-native/PATTERNS-SCREENS.md) | Snapshot lifetime, work areas, primary selection, backend detection. Expands Architecture 9. |
| [PATTERNS-FONTS.md](docs/manuals/book-of-native/PATTERNS-FONTS.md) | Stock/portable font ownership, byte-backed registration, measurement/rasterization and platform discovery. Expands Architecture 10. |
| [PATTERNS-CLIPBOARD-TEXT-EDITING.md](docs/manuals/book-of-native/PATTERNS-CLIPBOARD-TEXT-EDITING.md) | Typed clipboard transactions, editor modes, live validation, selection, clipboard commands. Expands Architecture 11–12. |
| [PATTERNS-TABLE-VIEW.md](docs/manuals/book-of-native/PATTERNS-TABLE-VIEW.md) | Model ownership, stable row identity, virtualization, grouping, search, backend adaptation. Expands Architecture 13. |
| [PATTERNS-CODE-EDIT.md](docs/manuals/book-of-native/PATTERNS-CODE-EDIT.md) | Canonical source storage, overlays, lexers, completion, shared painting, backend input translation. Expands Architecture 14. |
| [PATTERNS-TREE-VIEW.md](docs/manuals/book-of-native/PATTERNS-TREE-VIEW.md) | Owned hierarchy, stable IDs, visible rows, selection/disclosure, native adapters and scrolling. Expands Architecture 15. |
| [PATTERNS-SPLIT-VIEWS-AND-TABS.md](docs/manuals/book-of-native/PATTERNS-SPLIT-VIEWS-AND-TABS.md) | Split/tab layout ownership, native content transitions, floating shells, interaction, themed painting, persistence. Expands Architecture 16. |
| [PATTERNS-INPUT-DIALOGS-WINDOW-CHROME.md](docs/manuals/book-of-native/PATTERNS-INPUT-DIALOGS-WINDOW-CHROME.md) | File icons, special directories, settings navigation, date/time pickers, combo and list boxes, directory and message dialogs, non-client rulers, status bars, native adaptation, extensibility. Expands Architecture 17. |
| [PATTERNS-PANELS-AND-CANVASES.md](docs/manuals/book-of-native/PATTERNS-PANELS-AND-CANVASES.md) | Container versus drawing-surface roles, explicit child lifecycle, chrome versus client geometry, 32-bit content bounds, scrollbar resolution, painting order. Expands Architecture 18–19. |
| [PATTERNS-BACKGROUND-SERVICES.md](docs/manuals/book-of-native/PATTERNS-BACKGROUND-SERVICES.md) | Scoped UI delivery, bounded PCM peers, child ownership and shutdown. Expands Architecture 20. |
| [PATTERNS-IMAGE-SHADERS.md](docs/manuals/book-of-native/PATTERNS-IMAGE-SHADERS.md) | Immutable portable CPU image programs, typed properties, canvas composition, multipass/history, weak paced delivery and bounded execution. Expands Architecture 21. |
| [CONFIGURATION.md](docs/manuals/book-of-native/CONFIGURATION.md) | Typed persistent settings, app-owned identity, timeout caches, OS stores, safe file publication and verification. Expands Architecture 8 and 17. |
| [RESOURCES.md](docs/manuals/book-of-native/RESOURCES.md) | Resource ownership, automatic backend profiles, variant ranking, strict JSON manifest, v1 binary format and embedding. Expands Architecture 17. |
| [FEATURE-MATRIX.md](docs/manuals/book-of-native/FEATURE-MATRIX.md) | Per-backend feature and test status for what is implemented now. |

Architecture Sections 10 (Fonts) and 15 (Classic trees) now have matching
internal pattern chapters. The application-side references remain
[Drawing primitives](docs/manuals/book-of-native/DRAWING-PRIMITIVES.md) and
[collection/disclosure controls](docs/manuals/programming-native/13-COLLECTION-AND-DISCLOSURE-CONTROLS.md).

## Programming Native — `docs/manuals/programming-native/`

Teaches *how to write applications against the library*. Complete runnable
programs and focused snippets; this is where educational example code lives
instead of a separate examples source tree. Index:
[docs/manuals/PROGRAMMING-NATIVE.md](docs/manuals/PROGRAMMING-NATIVE.md) — how
a native program is organized, the 23-chapter table of contents, the complete
control index, and build instructions.

| Chapter | Contents |
| --- | --- |
| [01-FIRST-APPLICATION.md](docs/manuals/programming-native/01-FIRST-APPLICATION.md) | The smallest program: `app_wnd` passed to `app::run()`. |
| [02-PAINTING-AND-INPUT.md](docs/manuals/programming-native/02-PAINTING-AND-INPUT.md) | Deriving a window class, paint events, mouse input. |
| [03-MENUS-AND-COMMANDS.md](docs/manuals/programming-native/03-MENUS-AND-COMMANDS.md) | The `main_menu` model, construction order, commands and checkable options. |
| [04-BUTTONS.md](docs/manuals/programming-native/04-BUTTONS.md) | Control objects and the native-resource creation lifecycle. |
| [05-CONFIGURING-CONTROLS.md](docs/manuals/programming-native/05-CONFIGURING-CONTROLS.md) | Geometry constructors and post-creation changes. |
| [06-ABSOLUTE-LAYOUT.md](docs/manuals/programming-native/06-ABSOLUTE-LAYOUT.md) | `absolute_layout_manager`. |
| [07-GRID-LAYOUT.md](docs/manuals/programming-native/07-GRID-LAYOUT.md) | `grid_layout_manager`, tracks, nesting. |
| [08-SELECTION-CONTROLS.md](docs/manuals/programming-native/08-SELECTION-CONTROLS.md) | `check`, `radio`, `list`. |
| [09-OWNED-WINDOWS-AND-DIALOGS.md](docs/manuals/programming-native/09-OWNED-WINDOWS-AND-DIALOGS.md) | Owned/modeless/modal windows and standard file dialogs. |
| [10-GRAPHICS-IMAGES-FONTS-THEMES.md](docs/manuals/programming-native/10-GRAPHICS-IMAGES-FONTS-THEMES.md) | The `gpx` drawing interface, images, fonts, themes. |
| [11-CLIPBOARD-AND-TEXT-EDITING.md](docs/manuals/programming-native/11-CLIPBOARD-AND-TEXT-EDITING.md) | UTF-8 encoding boundary, clipboard, text controls. |
| [12-BUILDING-AND-DISTRIBUTING.md](docs/manuals/programming-native/12-BUILDING-AND-DISTRIBUTING.md) | The eleven build selections (eight Linux toolkits plus Windows, Haiku, macOS), linking, distribution, resource compilation, loading, writing and embedding. |
| [13-COLLECTION-AND-DISCLOSURE-CONTROLS.md](docs/manuals/programming-native/13-COLLECTION-AND-DISCLOSURE-CONTROLS.md) | `accordion`, `icon_view`, `tree_view`. |
| [14-ADVANCED-TABLE-VIEWS.md](docs/manuals/programming-native/14-ADVANCED-TABLE-VIEWS.md) | `list` versus `table_view`, models, virtualization. |
| [15-SOURCE-EDITING.md](docs/manuals/programming-native/15-SOURCE-EDITING.md) | `code_edit`: line numbers, syntax styles, source UTF-8. |
| [16-SPLIT-VIEWS-AND-TABS.md](docs/manuals/programming-native/16-SPLIT-VIEWS-AND-TABS.md) | `split_view` and native tab controls. |
| [17-INPUT-DIALOGS-AND-WINDOW-CHROME.md](docs/manuals/programming-native/17-INPUT-DIALOGS-AND-WINDOW-CHROME.md) | File icons, special directories, choice controls, OS dialogs, rulers/status, and a complete choice/dialog program; links to Chapters 21–22. |
| [18-PANELS-AND-CANVASES.md](docs/manuals/programming-native/18-PANELS-AND-CANVASES.md) | `panel` grouping and child lifecycle, `canvas` painting, scrolling, scrollbar policy, and rulers. |
| [19-BACKGROUND-WORK-AND-SERVICES.md](docs/manuals/programming-native/19-BACKGROUND-WORK-AND-SERVICES.md) | C++20 workers, scoped UI results, PCM output, child helpers and interactive acceptance. |
| [20-IMAGE-SHADERS.md](docs/manuals/programming-native/20-IMAGE-SHADERS.md) | Shader-view lifecycle, source ownership, typed parameters, portable expression authoring/package format, fitting, animation, fallback and mouse acceptance. |
| [21-SETTINGS-AND-PICKERS.md](docs/manuals/programming-native/21-SETTINGS-AND-PICKERS.md) | Searchable settings pages, shared icons, date/time ranges, excluded holidays/weekdays, validators, and a complete booking program. |
| [22-TOOLBARS-AND-PROPERTIES.md](docs/manuals/programming-native/22-TOOLBARS-AND-PROPERTIES.md) | Edge toolbars, status, typed properties, custom dropdown ownership, and a complete inspector program. |
| [23-PERSISTENT-CONFIGURATION.md](docs/manuals/programming-native/23-PERSISTENT-CONFIGURATION.md) | Automatic argv filename/app-name namespaces, typed defaults, implicit reads, assignment writes, timeout caches and a complete persistent counter. |

## AI application generation

These resources teach consumption of the public library; they do not install
agents or change runner permissions. Skills link to maintained examples and
headers rather than duplicating an API reference.

| Document | Contents |
| --- | --- |
| [docs/skills/README.md](docs/skills/README.md) | Skill catalog and checkout-relative loading guidance. |
| [native-app/SKILL.md](docs/skills/native-app/SKILL.md) | Application entry, ownership, creation, public API and SDK build workflow. |
| [native-build/SKILL.md](docs/skills/native-build/SKILL.md) | All supported target SDKs, build/runtime dependency checks, SDL2 stock fonts and distribution payloads. |
| [native-controls/SKILL.md](docs/skills/native-controls/SKILL.md) | Control selection, composition, signals and native presentation rules. |
| [native-verify/SKILL.md](docs/skills/native-verify/SKILL.md) | Scoped compile/runtime/visual acceptance and truthful result reporting. |
| [docs/agents/README.md](docs/agents/README.md) | Provider-neutral role catalog and invocation boundaries. |
| [APPLICATION-BUILDER.md](docs/agents/APPLICATION-BUILDER.md) | Application implementation role and deliverables. |
| [UI-REVIEWER.md](docs/agents/UI-REVIEWER.md) | Evidence-based ownership, control and interaction review role. |
| [BACKEND-VERIFIER.md](docs/agents/BACKEND-VERIFIER.md) | SDK build and target-desktop verification role. |
| [docs/ai/README.md](docs/ai/README.md) | Minimal context-loading route and vertical-slice workflow for generators. |
| [REQUEST-TEMPLATE.md](docs/ai/REQUEST-TEMPLATE.md) | Application request fields and reproducible implementation handoff. |

## Notes — `docs/notes/`

Exceptional material only: remote builds, unusual host requirements, open
issues, and consumer acceptance records. Standard local and Docker build instructions do
**not** belong here — they belong in the book. Index:
[docs/notes/README.md](docs/notes/README.md), which states what qualifies.

| Document | Contents |
| --- | --- |
| [CPC-UAT.md](docs/notes/CPC-UAT.md) | CPC consumer acceptance, input/menu/title repairs, destination packaging and graphics-driver findings, and remaining limits. |
| [CUSTOM.md](docs/notes/CUSTOM.md) | Native-versus-custom control audit. Per backend, per public control: native (**N**), hybrid (**H**), library-painted (**C**), or external helper (**E**), plus applied native replacements and deliberately retained custom implementations with reasons. Carries an audit date. |
| [INFINITY.md](docs/notes/INFINITY.md) | Infinity/nemu migration, implemented input/audio/background/process contracts, manual acceptance entry point and outstanding GEM/macOS verification constraints. |
| [BACKEND-OPEN-ISSUES.md](docs/notes/BACKEND-OPEN-ISSUES.md) | Backend-level issues that are real today, plus the runtime-tested versus in-progress backend status. |
| [ELEMENTARY-VM-RUNTIME.md](docs/notes/ELEMENTARY-VM-RUNTIME.md) | Docker binary deployment to `ssh echo`, private runtime dependencies, Pantheon Wayland verification and current GUI timeouts. |
| [HAIKU-REMOTE-RUNTIME.md](docs/notes/HAIKU-REMOTE-RUNTIME.md) | Haiku workflow: Docker cross-build, `scp` deploy and GDB over `ssh hotel`, and what is verified. |
| [MACOS-REMOTE-RUNTIME.md](docs/notes/MACOS-REMOTE-RUNTIME.md) | Remote macOS workflow from Linux against VM host `mike`, `MAC_REMOTE_*` settings, driving scripts, AppKit/GLSL regression and sanitizer commands, desktop permissions, and visual-coverage limits. |
| [WINDOWS-VM-RUNTIME.md](docs/notes/WINDOWS-VM-RUNTIME.md) | Native Windows 11 VM deployment, key-only SSH, interactive desktop GDBserver and the F5 tunnel lifecycle. |

## Other

| Document | Contents |
| --- | --- |
| [src/assets/navigation/README.md](src/assets/navigation/README.md) | Pinned Font Awesome Free navigation artwork, CC BY 4.0 attribution, tile adaptations and embedded-PNG regeneration. |
| [src/assets/retro-terminal/README.md](src/assets/retro-terminal/README.md) | Pinned upstream shader/font provenance, GPL/CC-BY-SA notices, selected CPU port differences and executable asset deployment. |
| [lib/native/third_party/README.md](lib/native/third_party/README.md) | Provenance and pinned upstream commit for the vendored `stb_truetype.h`, and its exemption from local formatting and file-length conventions. |

---

# Part 3 — Documentation obligations

## Refresh obligations

Documentation must be refreshed in the same commit as the code change that
invalidates it. Use this table to find what a change touches.

| If you change… | Refresh |
| --- | --- |
| Public API in `include/native.h` | The relevant [ARCHITECTURE.md](docs/standards/ARCHITECTURE.md) section, the book chapter that expands it, and the Programming Native chapter that teaches it. |
| A control's implementation on any backend | [CUSTOM.md](docs/notes/CUSTOM.md) (kind mark and audit date) and [FEATURE-MATRIX.md](docs/manuals/book-of-native/FEATURE-MATRIX.md). |
| Backend feature coverage or test status | [FEATURE-MATRIX.md](docs/manuals/book-of-native/FEATURE-MATRIX.md) and, if the runtime status changed, [README.md](README.md), [BOOK-OF-NATIVE.md](docs/manuals/BOOK-OF-NATIVE.md) "Current scope", and [BACKEND-OPEN-ISSUES.md](docs/notes/BACKEND-OPEN-ISSUES.md). |
| Build paths, CMake targets, or Docker images | [README.md](README.md), the build system rules in Part 1 of this file, [GETTING-STARTED.md](docs/manuals/book-of-native/GETTING-STARTED.md), [BUILD-SYSTEM.md](docs/manuals/book-of-native/BUILD-SYSTEM.md), [12-BUILDING-AND-DISTRIBUTING.md](docs/manuals/programming-native/12-BUILDING-AND-DISTRIBUTING.md), and `.vscode/launch.json` / `.vscode/tasks.json`. |
| Architectural layering or binding rules | [ARCHITECTURE.md](docs/standards/ARCHITECTURE.md), the architecture rules in Part 1 of this file, and [PATTERNS-LAYERING.md](docs/manuals/book-of-native/PATTERNS-LAYERING.md). |
| The `wnd` base contract — geometry derivation, paint sequence, hierarchy, or a new protected hook | [ARCHITECTURE.md](docs/standards/ARCHITECTURE.md) Section 5, [PATTERNS-WINDOWS.md](docs/manuals/book-of-native/PATTERNS-WINDOWS.md), [PATTERNS-PAINTING.md](docs/manuals/book-of-native/PATTERNS-PAINTING.md), and any chapter describing a control that overrides the hook. Every window type inherits the change, so the sweep is wider than the control that motivated it. |
| Add or move a test executable | [BUILD-SYSTEM.md](docs/manuals/book-of-native/BUILD-SYSTEM.md) test table, and `tests/CMakeLists.txt`. |
| Application tutorials or AI guidance | The relevant manual chapter and control index, linked skills/agent instructions, and the documentation map above. Keep examples aligned with current public headers. |
| A remote or unusual host workflow | The matching note in [docs/notes/](docs/notes/), and its entry in [docs/notes/README.md](docs/notes/README.md). |
| A vendored third-party file | [lib/native/third_party/README.md](lib/native/third_party/README.md). |

Every new control, and every existing control added to another backend, must
record its **N**, **H**, **C**, or **E** kind in `CUSTOM.md` in the same
commit. Every **C** entry must also have a concrete justification in the
reviewed-proposals table; an unexplained custom implementation is a defect.

## Documentation conventions

- Keep docs aligned with the actual build flow.
- Keep current behavior in manuals and dated verification in the feature matrix
  or UAT reports. Remove superseded proposals and empty inventories after
  preserving any active constraints in the relevant chapter or issue register.
  Git history retains retired material; preserve original UAT observations.
- Keep actionable TODOs beside their code; record user-visible limitations in
  the backend issue register rather than duplicating a source-marker inventory.
- Markdown file names use uppercase words separated by hyphens with a
  lowercase `.md` suffix, for example `BACKEND-OPEN-ISSUES.md`. Conventional
  single-word names such as `README.md` remain valid.
- [BOOK-OF-NATIVE.md](docs/manuals/BOOK-OF-NATIVE.md) and
  `docs/manuals/book-of-native/` describe how the current code works; they are
  not a roadmap. No speculative features, no future plans, no "coming soon".
- If a feature is not implemented, leave it out until the code exists.
- Prefer backend-agnostic explanations in the book when the same pattern is
  shared.
- Use `docs/notes/` only for exceptional cases such as remote builds or unusual
  host requirements. Do not keep normal Docker build instructions there.
- Do not maintain generated API docs; `docs/api` stays absent until that work
  is intentionally started.
- Adding a new note also means adding its line to
  [docs/notes/README.md](docs/notes/README.md); adding a chapter also means
  adding it to its manual's table of contents — and adding either means adding
  a row to the documentation map above.

## High-quality contributor prompts

Use prompts like these when asking an agent or contributor to work on the
codebase. They are intentionally specific and should be preferred over vague
requests.

### Build and infrastructure

- "Update the top-level CMake workflow so Linux X11 and SDL2 builds run through the Docker-backed targets, and keep VS Code debug tasks aligned with the same paths."
- "Refactor the Linux build output layout so toolkit-specific builds live under `build/linux-*` without breaking the Docker CMake targets or debugger launch paths."

### General feature work

- "Implement the feature inside the correct layer: core logic in `lib/native/`, OS integration in `lib/native/platforms/`, toolkit behavior in `lib/native/toolkits/`, and keep the public headers in `include/` pure C++."
- "When changing build or backend behavior, update the code, docs, and VS Code launch/build integration together."

### Standalone configuration component

`scripts/cmake/configuration/` builds `native_configuration` for non-UI
consumers from the shared Native sources. Build it in the platform SDK (remote
Apple toolchain on macOS), with outputs below root `build/`. Changes to shared
configuration must preserve both this component and the full `native` library.
System scope excludes user preferences; portable shipped defaults are read-only.
