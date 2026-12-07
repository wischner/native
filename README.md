![status.badge] [![language.badge]][language.url] [![standard.badge]][standard.url] [![license.badge]][license.url]

# Native

_by Tomaz Stih_

Native is a C++20 UI library for Linux, Windows, Haiku and macOS. It presents
one pure C++ interface over native platform and toolkit controls, with shared
implementations where a toolkit has no equivalent. The library is intended
to stay readable enough to teach how cross-platform UI libraries work.

Start with [Programming Native](docs/manuals/PROGRAMMING-NATIVE.md) to write
applications, or [The Book of Native](docs/manuals/BOOK-OF-NATIVE.md) to work
on the implementation. The [documentation index](docs/README.md) also links
standards, runtime notes, reusable skills and AI application guidance.

## Features

- Native windows, menus, text editing, clipboard, settings, date/time pickers,
  toolbars and property editors, with explicit ownership and keyboard order.
- Trees, icon views and model-backed tables with grouping, virtual rows,
  resizable/reorderable columns and application-owned sorting.
- Open, save and folder dialogs with filesystem paths and filters such as
  `*.txt;*.md`. Native filter choices or combined masks follow each toolkit;
  [the dialog chapter](docs/manuals/programming-native/09-OWNED-WINDOWS-AND-DIALOGS.md)
  explains multiple-selection and presentation differences.
- Layouts, structural panels, scrollable drawing canvases, docking splits,
  tabs and floating panes.
- Images, portable fonts, theme drawing, eager resize/dither transforms,
  resource packs and typed persistent configuration.
- Physical keyboard events, capability-checked pointer capture, background
  delivery, bounded audio/process services, and programmable CPU image shaders
  with a separate optional OpenGL profile.

The [control index](docs/manuals/PROGRAMMING-NATIVE.md#find-every-control) links
examples for every control. The [native/custom audit](docs/notes/CUSTOM.md)
explains which backends use native widgets, composition or shared painting.
Capabilities and verification depth differ by backend; see the
[feature matrix](docs/manuals/book-of-native/FEATURE-MATRIX.md) and
[open issues](docs/notes/BACKEND-OPEN-ISSUES.md).

## Minimal application

```cpp
#include <native.h>

int program(int, char **) {
    native::app_wnd window("Hello, Native", 100, 100, 640, 480);
    return native::app::run(window);
}
```

Use `program()` instead of supplying a platform-specific entry point. See
[First application](docs/manuals/programming-native/01-FIRST-APPLICATION.md)
for construction, events and window icons.

## Building

The host needs CMake 3.20 or newer and Docker. Backend compilers and development
libraries come from the SDK images. Configure the host control tree, then
choose a target:

```bash
cmake -S . -B build/cmake
cmake --build build/cmake --target docker-x11
```

| Backend | CMake target | Output directory | Development dependencies supplied by SDK |
| --- | --- | --- | --- |
| GTK4 Wayland | `docker-wayland` | `build/linux-wayland/` | GTK 4.14, GtkSourceView 5, GLib/GIO, Cairo/Pango, EGL, SVG pixbuf loader |
| elementary OS | `docker-elementary` | `build/linux-elementary/` | GTK stack plus Granite 7 C API and desktop schemas |
| X11/Athena | `docker-x11` | `build/linux-x11/` | Xlib, Xt, Xaw, Xrandr, pixman |
| SDL2 | `docker-sdl2` | `build/linux-sdl2/` | SDL2, Xlib; optional SDL2_ttf and Fontconfig |
| Motif/CDE | `docker-openmotif` | `build/linux-openmotif/` | Xlib, Xt, Motif and CDE |
| OPEN LOOK | `docker-openlook` | `build/linux-openlook/` | XView, OLGX, Xlib, Xrandr, libtirpc and olwm |
| Window Maker | `docker-wmaker` | `build/linux-wmaker/` | WINGs, WUtil, wraster, Xlib/Xrandr and Pango/Xft |
| GEM direct | `docker-gemix` | `build/linux-gemix/` | Published GEMix SDK, AES/VDI and Rasta presenter |
| GEM via gemd | `docker-gemix-gemd` | `build/linux-gemix-gemd/` | Same SDK with serialized libgem/gemd transport |
| Windows | `docker-win` | `build/windows-mingw-w64/` | MinGW-w64 GCC 13, Windows App SDK 1.8 and C++/WinRT headers |
| Haiku | `docker-haiku` | `build/haiku/` | Haiku cross-toolchain, shared-kit headers, `libshared` and `localestub` |

macOS is the development-build exception. After validating shared C++ with a
Docker/GCC target, use the configured Mac's Apple SDK:

```bash
scripts/macos/remote/build.sh
```

The remote workflow checks Command Line Tools and CMake before synchronizing
sources to `mike`. See [macOS setup](docs/notes/MACOS-REMOTE-RUNTIME.md).

Normal backend builds produce `libnative.a`, `src/vision` and `tools/rc/rc`
(with `.exe` on Windows). Keep backend build directories separate. The
[build chapter](docs/manuals/book-of-native/BUILD-SYSTEM.md) documents SDK
images, compiler checks, locking, release packaging and test targets.

The GTK/elementary, Windows, OPEN LOOK and Window Maker targets build their
local SDK images automatically. OPEN LOOK uses `native-openlook-sdk:3`, based
on SDK 1.7.0, with the aligned OLGX button API, menu spacing and text-scroll
fixes. Window Maker
uses `native-wmaker-sdk:1` with WINGs lifetime and file-filter fixes. Rebuild through
these targets after SDK patch changes and restart sessions to load the result.
GEM uses the published SDK 1.7.0 image; update its matching libraries, gemd and
clients together. No sibling GEM checkout is required.

Linux image I/O uses libpng/libjpeg; Windows, Haiku and macOS use native codecs.
Portable fonts use the attributed vendored rasterizer. Include SDL2_ttf,
Fontconfig configuration and usable fonts in normal SDL deployments to avoid
bitmap stock-text fallback. See the
[font preflight](docs/manuals/programming-native/12-BUILDING-AND-DISTRIBUTING.md#sdl2-font-preflight).
Windows requires x64 Windows App Runtime 1.8; the deployment script stages
matching compiler runtime and bootstrap DLLs. Non-SDL Linux audio loads ALSA
optionally. Haiku GLSL optionally loads Mesa OSMesa; the tested Mesa 22.0.5
runtime requires `GALLIUM_DRIVER=softpipe`.

Numeric `vMAJOR.MINOR.PATCH` releases provide SDK archives with public headers,
libraries, notices and a relocatable `Native::Native` CMake target. They omit
Vision and demos. macOS release packages target Intel x86_64. See
[using an SDK](docs/manuals/programming-native/12-BUILDING-AND-DISTRIBUTING.md#prebuilt-sdk-packages)
for consumer setup and runtime prerequisites.

Amiga is a runtime qualification target only. `docker-amiga-check` currently
fails its C++ threading/filesystem checks and produces no Native UI library
or Vision binary. [The review record](docs/ADJUST.md) retains the evidence.

## Running and testing

Use the backend's matching desktop and the maintained F5 profile. Motif/CDE,
OPEN LOOK and Window Maker use separate Docker/Xephyr sessions; for example:

```bash
scripts/linux/toolkit-session-run.sh openlook ./build/linux-openlook/src/vision
```

X11 uses monochrome Xephyr/TWM. GTK uses Wayland only. **Elementary OS, VM**
deploys to `echo`; **Windows 11, VM** to `whiskey`; **Haiku, VM** to `hotel`.
Mac runs on `mike`. **GEM, Rasta@SDL2** runs the image-provided viewer, gemd and
GDB together. Desktop requirements and launch commands are in
[Getting started](docs/manuals/book-of-native/GETTING-STARTED.md) and the
[remote runtime notes](docs/notes/README.md).

Run tests inside the SDK or target environment that built them. Preserve the
checkout's absolute path when mounting an existing CMake build tree:

```bash
docker run --rm -v "$PWD:$PWD" -w "$PWD" \
  wischner/gcc-x86_64-linux-sdl:latest \
  ctest --test-dir build/linux-sdl2 --output-on-failure \
    -R 'native_(core|file_filter_api)_tests'
```

The latest [whole-library audit](docs/manuals/book-of-native/FEATURE-MATRIX.md#whole-library-uat-catalogue-and-parity-audit-2026-12-03)
and its [2026-12-04 follow-up](docs/manuals/book-of-native/FEATURE-MATRIX.md#collection-close-and-message-box-regressions-2026-12-04)
record all eleven Docker builds, every Linux suite, the remote Mac suite and
native close/runtime checks on the Windows, Haiku and elementary VMs.
Build success and automated tests do not establish visual acceptance.

Vision provides these acceptance windows:

| Option | Exercises |
| --- | --- |
| `--uat-tables` | Column sorting/resizing/reordering, groups and scrolling |
| `--uat-files <directory>` | Open/save/folder panels and compound filters |
| `--uat-workbench` | Password entry, tab strip, standard icons, resize/dither, persistent counter, screens, drag capture and icon text |
| `--split-view`, `--input-chrome` | Split views, four-edge tabs, combos, list box, rulers, status bar, folder and message dialogs |
| `--new-features` | Resources, icons, canvas input, hosted toolbar and rulers; add `--features-smoke` for automated checks |
| `--collections` | Accordion, icon views and tree view; window-manager close after use |
| `--settings` | Searchable settings pages and date/time restrictions |
| `--properties` | Toolbars, property types and custom dropdowns |
| `--edit-form` | Tab order, validation and Enter-as-Tab |
| `--infinity-test` | Keyboard, audio and background services |
| `--mouse-shaders` | Pointer handling and programmable image effects |
| `--retro-terminal` | Original GLSL terminal effects; add `--terminal-smoke` for paint/close checks |

Keep the complete `retro-terminal/` assets and notices beside Vision. See the
[asset provenance](src/assets/retro-terminal/README.md) and
[terminal tutorial](docs/manuals/programming-native/20-IMAGE-SHADERS.md#terminal-acceptance-application).
Navigation artwork has [separate attribution](src/assets/navigation/README.md).

[UAT](docs/uat/README.md) follows builds and automated regressions. Prepare a
revision-stamped checklist with `python3 scripts/uat/run.py --backend <backend>`.
The catalogue covers the whole public library in 89 scenarios across 17
areas, each declaring the backends it applies to (`--list` shows the counts).
Code fixes remain awaiting UAT until manually exercised on the matching
desktop.

## Contributing

Read [AGENTS.md](AGENTS.md) for repository structure and refresh obligations,
and the [architecture](docs/standards/ARCHITECTURE.md) and
[C++ style](docs/standards/CPP-CODING-STYLE.md) standards before changing code.
Keep temporary outputs under root `build/` and update affected chapters with
the implementation. Validate documentation with `python3 scripts/docs/check.py`;
[the build book](docs/manuals/book-of-native/BUILD-SYSTEM.md#check-book-examples-and-documentation-links)
also documents GCC syntax checks of complete tutorial programs.

[language.url]: https://isocpp.org/
[language.badge]: https://img.shields.io/badge/language-C++-blue.svg
[standard.url]: https://en.wikipedia.org/wiki/C%2B%2B#Standardization
[standard.badge]: https://img.shields.io/badge/C%2B%2B-20-blue.svg
[license.url]: LICENSE
[license.badge]: https://img.shields.io/badge/license-MIT-blue.svg
[status.badge]: https://img.shields.io/badge/status-unstable-red.svg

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
See [configuration](docs/manuals/book-of-native/CONFIGURATION.md) for scopes and precedence.
