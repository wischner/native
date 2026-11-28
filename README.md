![status.badge] [![language.badge]][language.url] [![standard.badge]][standard.url] [![license.badge]][license.url]

# Welcome to native

_by Tomaz Stih_

**native** is a minimal, cross-platform UI library targeting **Linux**, **Windows**, **Haiku**, and **macOS**. It is designed to serve as a lightweight abstraction layer over the native UI toolkits provided by each operating system, exposing a consistent and modern C++ interface.

The focus is on **clarity**, **minimalism**, and **practicality**:

- Minimal code to achieve common UI tasks.
- Consistent, lowercase API design inspired by the C++ standard library.
- No console application support—this is strictly for graphical user interfaces.

## Why another UI library?

**native** is not intended to compete with larger frameworks. Instead, it serves two main purposes:

1. It provides a clean, modern C++ API for simple and native UI
   development across four operating systems.
2. It is written in the open, **chapter by chapter**, allowing developers to understand exactly how each component works.  
   The development process is transparent, aiming to demystify cross-platform UI programming.

If you are looking for a straightforward, understandable UI library, or if you want to learn how to build one from scratch, **native** may be of interest.

## Features

- **Backend coverage today**: Linux (X11/Athena, SDL2, OpenMotif,
  OPEN LOOK/XView, Window Maker/WINGs, GEMix, GTK Wayland, and elementary OS), Windows (Win32/WinUI),
  Haiku (API), and macOS (Cocoa)
- **Native controls**: Direct use of system-native widgets and event loops
- **Explicit keyboard order**: Positive `tab_order` values enable Tab/Shift+Tab
  traversal; zero means no stop. Single-line fields default to Enter-as-Tab;
  see [keyboard order](docs/manuals/programming-native/05-CONFIGURING-CONTROLS.md#keyboard-order)
- **Checkable menus**: Portable on/off commands on every backend, with silent
  state setters and automatic toggling before command notification; see
  [Menus and commands](docs/manuals/programming-native/03-MENUS-AND-COMMANDS.md)
- **Settings and civil pickers**: Menu-style `settings_sidebar` page builders
  with optional images and search, plus native date/time pickers with date ranges,
  holiday/weekday exclusions, availability predicates and minute steps
- **Classic trees**: Stable-ID hierarchical `tree_view` with native
  disclosure, selection, images, navigation, and scrolling on every backend
- **Structural panels**: Empty child containers that parent and lay out any
  control, nest freely, and work as tab or split content
- **Paintable canvases**: Child drawing surfaces with 32-bit content bounds,
  themed automatic scrollbars, and application-owned client painting
- **Docking workspaces**: Stable-ID split and tab layouts, draggable panes,
  modeless floating windows, pinning and edge auto-hide, compact captions,
  native-themed compass drop targets, and versioned persistence
- **Extensible controls**: Virtual behavior hooks and protected owner-draw
  stages whose base implementations retain standard native behavior
- **Standard file dialogs**: Native open/save panels with one portable modal
  result, `std::filesystem::path`, and filter model
- **Window icons**: One shared `img` passed to `app_wnd::set_icon()` is
  fitted for each platform: Win32 `WM_SETICON`, SDL2, EWMH plus Xt/XView/WINGs
  icons on X11 desktops, and the Dock image on macOS. On GEMix, the main
  window writes a missing desktop program icon. `app_wnd::set_icon_text()`
  sets the label under an iconified window on X11 desktops and in the macOS
  Dock. See
  [Window icon](docs/manuals/programming-native/01-FIRST-APPLICATION.md#window-icon)
- **Persistent configuration**: Typed settings with implicit reads, assignment writes,
  defaults and optional timeout caching; uses native per-user stores on each OS
  under `app::get_name()` (the executable filename unless explicitly set).
  See [Persistent configuration](docs/manuals/programming-native/23-PERSISTENT-CONFIGURATION.md).
- **Filesystem resources**: Exact-size native file/folder icons as PNG with
  generic fallbacks, plus typed special directories as `std::filesystem::path`
- **Clipboard and text editing**: Typed UTF-8/image clipboard transactions,
  native or emulated single-line/multiline editors, and live validation
- **Minimal and modern C++**: Clean code, few dependencies
- **Educational**: Open development process, detailed documentation in chapters
- **Consistent lowercase API**: Naming inspired by the C++ standard library

The November 17 consumer patch review fixes nested Motif pane geometry,
OPEN LOOK collection positions/multiline focus, and Haiku collection parenting.
Motif and OPEN LOOK focused desktop checks pass; Haiku is cross-build verified.
The [feature matrix](docs/manuals/book-of-native/FEATURE-MATRIX.md) records
scope and the OPEN LOOK text-width crash, resolved by the November 28 SDK
text-scroll repair. Configuration
folders are portable, including Haiku's user settings folder. The new typed
configuration API also handles persistence; its cache and native-storage tests
pass on Linux/SDL2, GEMix, Haiku, Windows and macOS.

Owned OPEN LOOK dialogs focus the first eligible explicit tab stop when opened
or reopened, allowing immediate typing in the first ordered text field.

OPEN LOOK consumer desktop corrections cover whitespace toolbar groups,
centered choice stacks, visible menu groups and explicit native Panel keyboard
navigation. Only controls with positive tab orders receive button/choice focus
indicators; toolbar combos and menu buttons remain outside that focus cycle. See the [feature matrix](docs/manuals/book-of-native/FEATURE-MATRIX.md#open-look-consumer-desktop-follow-up-2026-11-24)
for the focused validation and its limits.

The November 24 OPEN LOOK upgrade uses SDK 1.4.0 / OpenLook v0.5.0.
The Debug build, Vision smoke and debugger startup pass; 34/39 CTests pass.
The five failing checks also reproduce against SDK 1.3.1's runtime; see the
[upgrade validation](docs/manuals/book-of-native/FEATURE-MATRIX.md#open-look-sdk-140-upgrade-2026-11-24).
The November 28 file-dialog audit subsequently passes the full native OPEN LOOK
control runtime and the new SDK regression after repairing text scrolling.
Other historical failures are not reclassified by that focused run.

The [November 6 feature audit](docs/manuals/book-of-native/FEATURE-MATRIX.md#cross-backend-feature-audit-2026-11-06)
builds all maintained backends and passes all 351 registered test instances
on Linux, macOS, Windows and Haiku with the documented runtimes. The interface follow-up repairs native editing, toolbar
ownership, input consumption, ruler cancellation, initial layout and toolkit
resource cleanup. Use the matrix for exact verification scope and capability
limits, including GEM's ASCII keyboard transport.

## Minimal working native app

```cpp
//
// Demonstrates the smallest complete application built with native.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <native.h>

// Start the application with a mutable main window.
int program(int, char **) {
    native::app_wnd window("Hello World!");
    return native::app::run(window);
}
```

## Building

Numeric release tags such as `v1.2.3` trigger the
[SDK release workflow](.github/workflows/release-sdk.yml). You can also use
**Actions → Release SDKs → Run workflow** with no inputs to build the selected
branch and download SDKs from that run's artifacts. Enter an existing release
tag only when you also want to publish a GitHub Release. There is one
SDK archive per backend/architecture, including both GEM transports and
an Intel x86_64 macOS package. Each contains `libnative.a`,
all public headers, dependency libraries, notices, a dependency manifest,
and a relocatable `Native::Native` CMake target. Vision and demos are excluded.
Linux, Windows and Haiku use Docker; macOS uses GitHub macOS runners.
See [SDK releases](docs/manuals/book-of-native/BUILD-SYSTEM.md#sdk-releases)
for package boundaries, checks and local reproduction.

The host needs CMake 3.20 or newer and Docker. Backend compilers and
development packages come from the selected SDK image; macOS uses the
remote Apple SDK workflow. The SDK dependency overview is:

- X11 uses Xlib, Xrandr, pixman, Xt, and
  [Athena Widgets (Xaw)](https://xorg.freedesktop.org/releases/X11R7.7/doc/libXaw/libXaw.html).
- SDL2 uses SDL2 and Xlib on Linux. Optional SDL2_ttf loads stock fonts;
  optional Fontconfig resolves stock families directly without a shell.
  Include both in normal builds, with Fontconfig configuration and usable
  fonts on the destination, to avoid bitmap stock-text fallback. See the
  [font preflight](docs/manuals/programming-native/12-BUILDING-AND-DISTRIBUTING.md#sdl2-font-preflight)
  and [target build/packaging skill](docs/skills/native-build/SKILL.md).
  Missing either dependency falls back to bitmap stock text. Xlib supplies
  image clipboard formats missing from SDL2.
- Haiku date/time editors use the SDK's private shared-kit headers and
  `libshared`/`localestub`; the Docker SDK supplies them.
- Haiku GLSL optionally loads Mesa OSMesa at runtime. The tested Mesa 22.0.5
  requires GALLIUM_DRIVER=softpipe; its llvmpipe JIT is rejected before drawing.
  No Mesa development package is required by the Docker cross-build. CPU shader
  execution remains independent of this optional runtime.
- Linux graphics targets use libpng and libjpeg for PNG/JPEG image I/O;
  Windows, Haiku, and macOS use their native codec services.
- OpenMotif uses Xlib, Xt, and Motif.
- OPEN LOOK uses XView, OLGX, Xlib, Xrandr, and libtirpc. Its standard
  `File_chooser`, Panel controls, OpenMenu menus, Selection service, and OLGX
  painter remain native to the toolkit. Builds, F5 and standalone sessions
  use `native-openlook-sdk:2`, containing
  the pinned SDK 1.4.0 base plus desktop-height blank menu separators.
  The base contains [OpenLook v0.5.0](https://github.com/retro-vault/open-look/releases/tag/v0.5.0).
  Reconfigure `build/cmake` to migrate the stock image defaults, rebuild
  `docker-openlook`, and restart running sessions to use the updated XView
  libraries, compact menu-panel fitting and olwm.
- Window Maker uses WINGs, WUtil, wraster, Xlib, and Xrandr. WINGs supplies
  its windows, menus, controls, text editors, standard file panels, clipboard
  selection service, stock fonts, and native-look drawing resources.
- File dialogs use the standard OS or toolkit panel on Windows, macOS, Haiku,
  OpenMotif, OPEN LOOK, and Window Maker. GEMix uses its SDK extended open/save/folder selectors and standard AES
  alerts, including their native placement and modal behavior.
  X11/Athena composes its file and folder browser from native Xaw controls,
  with parent-centered placement and modal input grabs. SDL2 consistently uses its
  library-owned themed C++ filesystem browser for file open, file save, and folder
  selection.
- Portable TrueType/OpenType fonts use the vendored `stb_truetype`
  rasterizer, so file- and memory-backed fonts have the same metrics
  and pixels on every backend.

Build through the host control tree so each backend uses its documented
SDK. Debug builds enable `-Wall -Wextra -pedantic` and address/undefined
behavior sanitizers by default:

```bash
cmake -S . -B build/cmake
cmake --build build/cmake --target docker-wayland
cmake --build build/cmake --target docker-elementary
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

Complete application menus require the matching libgem/gemd pair in SDK
`1.5.1` or later (private protocol 3, up to 256 objects and strings). Pull the
updated image, rebuild consumers and restart gemd and its clients together;
protocol-2 clients cannot use the new server. Native reports nonpositive
menu installation results and preserves the preceding menu on rejection.

Both GEMix build targets use the published `wischner/gcc-x86_64-gemix:latest`
image. SDK `1.5.2` contains GEM revision
`89fdb8b83d7fb61395a3779b9b5690b1c88ecce3`: headers and Rasta-backend
libraries in `/usr/local` with `gemix-*` pkg-config files, plus `gemd`,
`resgen`, the GEM resources, and the recorded revision in
`/opt/gemix/share/metadata/gem.version`. Docker pulls the image on first use;
no local SDK image build and no sibling GEM checkout is needed.
SDK `1.5.2` removes the compact-frame gutter and extra corner strokes so
window status bars meet the outer border. Existing installations should pull
the updated image and rebuild; see the
[frame correction](docs/notes/BACKEND-OPEN-ISSUES.md#gem-compact-frame-gutter-2026-11-10).

Run tests in the same SDK that built them; see the
[build book](docs/manuals/book-of-native/BUILD-SYSTEM.md) for desktop fixtures
and headless launchers. For example, portable SDL tests run with:

```bash
docker run --rm -v "$PWD:/workspace" -w /workspace \
  wischner/gcc-x86_64-linux-sdl:latest \
  ctest --test-dir build/linux-sdl2 --output-on-failure \
    -R 'native_(core|settings_model)_tests'
```

The Docker-backed targets build:

- `WAYLAND` into `build/linux-wayland/`
- `ELEMENTARY` into `build/linux-elementary/`
- `X11` into `build/linux-x11/`
- `GEMix` into `build/linux-gemix/`
- `GEMix` with `libgem -> gemd -> AES/VDI` into `build/linux-gemix-gemd/`
- `SDL2` into `build/linux-sdl2/`
- `OpenMotif` into `build/linux-openmotif/`
- `OPENLOOK` into `build/linux-openlook/`
- `WMAKER` into `build/linux-wmaker/`
- Windows MinGW-w64/WinUI into `build/windows-mingw-w64/`
- Haiku into `build/haiku/`

`docker-win` first builds `docker-win-sdk`, the pinned
`native-windows-winui-sdk:24.04` image containing GCC 13 and generated
C++/WinRT headers for Windows App SDK 1.8. Windows settings navigation uses
the actual WinUI 3 NavigationView. Deploy its bootstrap DLL beside the
executable and install x64 Windows App Runtime 1.8 on the guest; the normal
VM preparation script stages the DLL and checks that prerequisite.

Each build contains the `native` static library, the `vision` UI application,
and the `native_rc` developer-tool target (`tools/rc/rc` under the backend
build directory). Library implementation lives in `lib/native/`; application
code lives in `src/`, and command-line tools live in `tools/`.

Current exercised runtime paths are:

- Linux X11 in monochrome TWM inside Xephyr. Select **Linux X11, Xephyr** for F5, or run `bash scripts/linux/x11/run-twm.sh` after
  the Docker build. The session runs entirely from the X11 image and follows
  the desktop scale. The current suite passes 21/21 under Xvfb and TWM,
  including modal panels, selection, editable fields and calendar popups.
  The Athena follow-up also checks visible field glyphs and real copy/paste,
  labeled search spacing, typed-match popup checkmarks, joined date/time
  fields, and nested-layout shrink allocation.
  Window images are dithered; their source pixels remain unchanged. Details are in
  [Build System](docs/manuals/book-of-native/BUILD-SYSTEM.md#monochrome-x11-runtime-session).
- Linux SDL2, with 27 CTests covering nested canvas composition, pointer
  capture, close policy, editable fields, table modifiers, completion input,
  tab child lists and themed calendar/time pickers. Repeated text rendering
  uses a bounded cache owned by each window renderer.
- Linux OPEN LOOK/XView in Docker with Xephyr and olwm. Its 24 CTests cover
  native modifier selection, source-editor keyboard/mouse completion, editable
  combo synchronization, calendar/time fields and damage copies that preserve
  windowless native editors.
- Linux Window Maker/WINGs in Docker with Xephyr and Window Maker
- **GEM, Rasta@SDL2** runs GEM through gemd with the image-provided SDL2
  Rasta viewer and GDB in `wischner/gcc-x86_64-gemix:latest`.
  Direct-backend regressions cover nested tab/split/canvas framebuffer
  composition and right/middle canvas button identity. The viewer uses 32-bit
  output with inversion off; Native drawing matches AES's white paper and
  black ink. The full-desktop screenshot and live GDB/MI viewer-close test
  pass. Closing Rasta also stops GDB, Vision and gemd. The November 6 suites
  pass 29/29 direct and 30/30 proxy tests. Menu detachment is checked against
  AES's native reserved-strip behavior.
- Windows MinGW binaries run natively in the Windows 11 VM; select
  **Windows 11, VM** for F5 through `ssh whiskey`. Changed-file deployment
  and a local VM DLL cache reduce repeat startup work (host Python 3.11+). See the
  [VM setup and debugging note](docs/notes/WINDOWS-VM-RUNTIME.md).
- Haiku binaries built locally through Docker, then deployed and debugged
  through `ssh hotel`; select **Haiku, VM** for F5.
- macOS AppKit, built natively with AppleClang and run on VM `mike`.
  Stock controls retain AppKit painting, including native splitters, tabs,
  table grids and row backgrounds. The 2026-10-21 VM Debug run passes 19/19
  CTests. Earlier six-test ASan/UBSan and targeted desktop checks cover image
  text, accordion scrolling and table contrast. The full-gallery interactive walkthrough is not yet
  complete. See [macOS remote runtime](docs/notes/MACOS-REMOTE-RUNTIME.md)
  for build, test and desktop-permission details.

The 2026-10-21 Debug build on macOS VM `mike` passes all 19 CTests.
LLDB Developer Tools authorization is enabled. The SSH debug session ends
automatically when Vision exits and retains interactive breakpoint stops.

The macOS remote build checks Apple Command Line Tools and CMake before
source synchronization, including `~/Applications/CMake.app` in its search
path. CMake probes `std::jthread`/`std::stop_token` and enables libc++
`-fexperimental-library` on Apple SDKs only when required.

Current additional build-verified path is:

- Linux OpenMotif through `docker-openmotif`

## The book of native

Explore the full, chapter-by-chapter explanation of how the **native** UI library is built.

[Read the book »](docs/manuals/BOOK-OF-NATIVE.md)

For application programming concepts and complete sample programs, read the
[Programming Native manual](docs/manuals/PROGRAMMING-NATIVE.md). Its
[control index](docs/manuals/PROGRAMMING-NATIVE.md#find-every-control) links
every concrete control to a step-by-step example. The
[documentation entry point](docs/README.md) also links the implementation book.

For AI-assisted application generation, start with the
[AI guide](docs/ai/README.md), reusable [skills](docs/skills/README.md),
and [agent roles](docs/agents/README.md). These use the public API and the
same maintained book examples; they require no particular model or runner.

[language.url]: https://isocpp.org/
[language.badge]: https://img.shields.io/badge/language-C++-blue.svg
[standard.url]: https://en.wikipedia.org/wiki/C%2B%2B#Standardization
[standard.badge]: https://img.shields.io/badge/C%2B%2B-20-blue.svg
[license.url]: https://github.com/tstih/nice/blob/master/LICENSE
[license.badge]: https://img.shields.io/badge/license-MIT-blue.svg
[status.badge]: https://img.shields.io/badge/status-unstable-red.svg

The **Settings and date/time pickers** gallery (`vision --settings`, also in
Window) opens a separate window with searchable General, Dates and Time pages. Try weekend
and recurring holiday exclusions, exclude individual dates, change minute
steps and toggle seconds. The public API and a complete preferences-window
example are in [Chapter 21](docs/manuals/programming-native/21-SETTINGS-AND-PICKERS.md).

The **Properties and toolbars** gallery (`vision --properties`) demonstrates
compact text/number/boolean/choice properties, custom dropdown canvases with
value converters, individual outer-border edges,
and multiple native or themed toolbars on all four sides. Mac uses native flat
AppKit accessory buttons and preserves native rounded preview buttons. Toolbar icons support
16x16, 24x24, and 32x32 sizes with live toolbar resizing; tools may be ordinary buttons, independent
sticky toggles, or exclusive tool groups. See the
[toolbar and inspector chapter](docs/manuals/programming-native/22-TOOLBARS-AND-PROPERTIES.md)
for construction and event examples. Native X11/Motif/WINGs border masks use
Xext's Shape extension; the macOS adapter uses QuartzCore.

## Physical input and background services

Native provides physical key press/release/reset events, bounded signed
16-bit mono/stereo PCM output, lifetime-scoped UI delivery for C++20 workers,
and shell-free bounded child-process capture. The
[background-services chapter](docs/manuals/programming-native/19-BACKGROUND-WORK-AND-SERVICES.md)
explains ownership and cancellation. Run the selected Vision binary with
`--infinity-test` for keyboard, audio and parallel-work acceptance.

Non-SDL Linux audio loads optional `libasound.so.2` at runtime; absence of
ALSA/default output makes `audio_out::open()` fail explicitly. Windows uses
WASAPI, macOS AudioToolbox and Haiku the media kit. The current GEMix SDK
provides `gem/input.h` and matching libraries/server, enabling physical held-key
input. Older AES-only SDKs report that capability unavailable. GEM keyboard
text remains ASCII-only; `app::get_unicode_text_input_supported()` reports
that separate limit. Current build/runtime evidence is recorded in the
feature matrix. A parent CMake project may link the `native` target through
`add_subdirectory()` without building Vision or Native's test suite.

## Pointer control and programmable image shaders

`wnd` now provides a hidden client cursor policy, enter/leave/cancel events,
rich absolute/relative motion and move-only capture leases. Capabilities expose
unavailable modes explicitly: SDL2 provides relative capture, X11-family and
Windows provide drag capture, and no adapter claims raw/unaccelerated motion.
See [Painting and input](docs/manuals/programming-native/02-PAINTING-AND-INPUT.md).

`shader_view` executes the same bounded programmable CPU image package on every
backend, including multipass/history and typed parameters. It uses the existing
canvas/image compositor; this CPU profile reports no GPU acceleration. The
separate `native-glsl-1` profile uses an owned OpenGL context, with live
capability reporting. Source-sized
passes suit small emulator frames; large effects can delay UI input. The
optional standard-library Python 3 packaging tool is a developer dependency
only. Run `vision --mouse-shaders` for the independently authored CRT demo and
native-editor/pointer acceptance. See the
[shader tutorial](docs/manuals/programming-native/20-IMAGE-SHADERS.md) and
[feature matrix](docs/manuals/book-of-native/FEATURE-MATRIX.md) for limits and evidence.

`vision --retro-terminal` executes the original cool-retro-term and Qt blur
GLSL pass bodies through a private offscreen OpenGL renderer.
It includes native command entry, amber/green/color presets and bounded shell
output. `--terminal-smoke` adds an automated paint-and-close acceptance check.
Keep the copied `retro-terminal/` assets and license notices beside Vision.
See [the terminal tutorial](docs/manuals/programming-native/20-IMAGE-SHADERS.md#terminal-acceptance-application)
for the selected effects, licensing, and the lack of PTY/full-screen program support.


Linux GLSL context coexistence is fixed in the EGL adapter: it preserves and
restores the surrounding EGL/GLX toolkit context, including accelerated SDL
renderers. Context failures now include the operation and EGL error code.
The original GLSL pipeline was verified on an Intel Iris Xe desktop. On
2026-10-14, the macOS Debug build on `leia` also passed four focused shader
and delivery tests (including real CGL context preservation) and the original
GLSL terminal smoke. These checks do not establish visual or performance
acceptance. Windows retains GLSL compile coverage; its VM lacks desktop OpenGL.
Haiku supports the portable CPU profile and optional software GLSL through Mesa
OSMesa, verified with GALLIUM_DRIVER=softpipe on the configured VM.


## Amiga runtime qualification and standards review

AmigaOS 3.1/m68k is not yet an implemented Native backend. The available
compiler's C++ runtime fails threading and filesystem qualification:

```bash
cmake -S . -B build/cmake
cmake --build build/cmake --target docker-amiga-check
```

This diagnostic uses the pinned image in `DOCKER_IMAGE_AMIGA`, records both
failures in `build/amiga-toolchain/`, and produces no Native library or Vision
binary. The matching VS Code task is **Check Amiga C++20 Runtime (Docker)**.
The [build chapter](docs/manuals/book-of-native/BUILD-SYSTEM.md) describes the
check; [ADJUST.md](docs/ADJUST.md) records required toolchain repairs, the
all-platform standards review, reproduced defects and adjustment acceptance.
Existing backend build selections remain unchanged. The 2026-10-15 repair
pass adds lifetime, rollback, geometry, real GLSL history, native-close and
worker-shutdown regressions. That dated run passed 141/141 Linux tests and 17/17 macOS tests; current
per-backend evidence is recorded in the feature matrix.
The native Windows VM passes 16 tests and skips two desktop-OpenGL tests.
Haiku passes all 18 regression executables with Mesa softpipe, including real
GLSL rendering and context ownership, without skips. Per-backend results and independently
reproduced SDK sanitizer exceptions are recorded in
[the feature matrix](docs/manuals/book-of-native/FEATURE-MATRIX.md).
Passing tests do not certify exhaustive standards compliance.

### Motif/CDE in Xephyr

Select **Linux Motif/CDE, Xephyr** for F5. The configuration builds with
`docker-openmotif` and runs GDB through the image's `cde-xephyr` helper in
`wischner/gcc-x86_64-linux-motif:latest`, which supplies CDE, Xephyr,
headers and libraries. No CDE VM or SSH setup is required.
For standalone execution:

```bash
./scripts/linux/toolkit-session-run.sh openmotif ./build/linux-openmotif/src/vision
```

The helper starts CDE services as container root on Docker's isolated
network, then runs the command as its CDE user. It forwards the host
X display or supplies a headless Xvfb parent. Debugging retains ASan/UBSan
with LeakSanitizer disabled under GDB.

## GTK 4.14 Wayland and elementary OS

Two independent toolkits are available: `WAYLAND` uses GTK 4.14's GDK Wayland
backend; `ELEMENTARY` adds Granite 7 through its C API. Both are written in C++
and restrict GDK to Wayland, with no X11 fallback or X socket forwarding.
Custom theme primitives reuse actual GTK/Granite widget snapshots and GTK CSS
part rendering. Windows retain native vector drawing through the device
transform; memory images rasterize the same native nodes.

```bash
cmake -S . -B build/cmake
cmake --build build/cmake --target docker-wayland
cmake --build build/cmake --target docker-elementary
```

The targets build the shared local `native-wayland-sdk:24.04` image from
`scripts/linux/wayland/Dockerfile`. Dependencies include GCC, GTK 4.14.x,
Granite 7.4, GtkSourceView 5.12, GLib/GIO, `gsettings-desktop-schemas`
(required by GraniteTimePicker), Cairo/Pango/HarfBuzz, Fontconfig,
xkbcommon, PNG/JPEG and EGL/Mesa. The image also contains Weston, elementary
icons and the pinned elementary OS 8 stylesheet. Outputs are
`build/linux-wayland/src/vision` and `build/linux-elementary/src/vision`.

Select **Elementary OS, VM** to build with Docker, deploy to `ssh echo`,
and debug Vision in the VM's existing Wayland desktop. Its deployment task
bundles GtkSourceView privately; no system package installation is needed.

Select **Linux GTK4, Wayland** in F5 for Docker execution on a host
Wayland desktop. Elementary uses only **Elementary OS, VM**, with its
installed desktop theme. See
[Build System](docs/manuals/book-of-native/BUILD-SYSTEM.md#gtk-414-wayland-and-elementary-os)
for the headless Weston test command and image provenance. Headless widget,
collection and terminal checks do not replace a Pantheon desktop acceptance
pass; advanced table/custom-paint and pointer limits are listed in the
[feature matrix](docs/manuals/book-of-native/FEATURE-MATRIX.md).

The [elementary VM runtime note](docs/notes/ELEMENTARY-VM-RUNTIME.md) records
Docker binary deployment to `ssh echo`, native-theme pixel comparisons,
current VM test results, and remaining desktop acceptance limits.

Vision’s settings navigation uses embedded [Font Awesome Free icons](src/assets/navigation/README.md),
licensed separately under CC BY 4.0. No installed icon font is required.

GEM physical input is available with the optional `gem/input.h` extension
and matching GEM libraries/server; the published AES-only SDK remains
unsupported for held keys. The C++ API and standard AES fallback are
unchanged. See [CPC acceptance](docs/notes/CPC-UAT.md) for validation and limitations.


## Resource packs

`native::resources` reads and writes portable `.resources` packs containing
named, typed byte assets with platform/toolkit/color/theme/size variants.
Named lookup selects a matching representation or its closest fallback.
`tools/rc/` compiles strict JSON manifests through the same public API and can
emit C++ bytes for executable embedding. X11 automatic profiles prefer monochrome artwork; GEMix prefers colour
artwork for its BGRA presenter; v1 does not detect live window theme or DPI.

Normal Docker backend builds include the compiler, without an additional JSON
or archive dependency. See [resource compiler commands](docs/manuals/book-of-native/BUILD-SYSTEM.md#resource-compiler),
[application usage](docs/manuals/programming-native/12-BUILDING-AND-DISTRIBUTING.md#resource-packs),
and the [format and selection contract](docs/manuals/book-of-native/RESOURCES.md).


Run `vision --new-features` for the combined resource/icon, canvas text and
mouse, hosted toolbar, ruler marker and em-font acceptance window. Add
`--features-smoke` for automated checks and exit. The
[walkthrough](docs/manuals/programming-native/22-TOOLBARS-AND-PROPERTIES.md#new-feature-acceptance-window)
distinguishes smoke checks from physical input acceptance.

Run `vision --edit-form` or choose **Window > Edit form and tab order**
for the keyboard traversal demo. It includes numbered single-line fields,
a digits-only validator, an Enter-as-Tab opt-out, multiline notes, an editable
combo, an order-zero field, and a checkbox that includes an optional tab stop.
Use Tab/Shift+Tab to traverse and Enter/Shift+Enter in the default single-line
fields. **Reset form** restores the samples and focuses the first field.

GEM uses matching 24-pixel standalone edit/combo and default-button heights.
The edit-form demo has tighter spacing; property-grid, toolbar and
settings editors retain their compact dimensions.

The edit form includes date/time pickers as individual tab stops. On GEM,
use Up/Down and Enter to adjust/commit fields, and F4/Alt+Down to open the
plain-bordered calendar; arrows navigate, Enter selects, Escape cancels.

Image processing provides two eager, portable filters:
`original >> native::resize(384, 272) >> native::dither()`. They execute left to
right, preserve the source, and return a resized black-and-white image with
alpha intact. GEM work areas present full colour through 32-bit BGRA overlays
on both transports; dithering is opt-in. See
[image filters](docs/manuals/book-of-native/DRAWING-PRIMITIVES.md#resize-and-dither)
and [GEM composition and SDK limits](docs/manuals/book-of-native/PATTERNS-PAINTING.md#gem-colour-composition).

OPEN LOOK SDK 2 also applies `scripts/linux/openlook/button-caption.patch`: ordinary
OLGX push-button captions are centered within their requested width, including
native dialog buttons. Menu rows and menu-mark buttons retain their alignment.
Deploy the matching XView and OLGX libraries together. Native buttons remain
XView controls (N); this changes the toolkit renderer, not application painting.

User acceptance testing follows builds and automated regressions. See the
[UAT catalogue](docs/uat/README.md); `vision --uat-tables` opens the initial
header/scrolling scenarios directly. Prepare a result sheet with
`python3 scripts/uat/run.py --backend <backend>` and keep manual outcomes
separate from automated test results.

File and folder acceptance runs with `vision --uat-files <directory>`; see the
[file-dialog scenarios](docs/uat/FILE-DIALOGS.md) and
[backend audit](docs/uat/runs/2026-11-28-file-dialogs.md). Open/save filters accept
both separate patterns and `*.txt;*.md`. The normal Docker targets refresh the
WINGs native-filter and XView narrow-field SDK fixes.
