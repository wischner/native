# Chapter 12: Building, Linking, and Distributing

Native has eleven build selections: eight Linux toolkits plus Windows,
Haiku, and macOS. Application source remains the same, but each selection has
its own compiler, link closure, and deployment requirements.

AI-assisted builds use [native-build](../../skills/native-build/SKILL.md) to
select the SDK, check optional features, and prepare the runtime payload for
any of these targets.

This chapter distinguishes three different lists:

- **Build dependencies** provide compilers, headers, CMake packages, and
  import or static libraries.
- **Link libraries** are the direct libraries named by Native's CMake target.
- **Runtime dependencies** must be present on the target machine. A package
  can declare them as system requirements or, when their licenses and ABI
  permit it, bundle them in an application-specific runtime.

## Application CMake target

Applications include only the portable API:

```cpp
#include <native.h>
```

Within this source tree, define an executable after `lib/native` has defined
the library and link the CMake target rather than a bare archive:

```cmake
add_executable(my_application
    main.cpp
)

target_link_libraries(my_application PRIVATE native)
```

`native` publishes the `include/` directory, requires C++20, and carries the
selected backend's link closure. Do not repeat toolkit headers in application
source. Avoid linking `build/.../lib/native/libnative.a` by hand: a static
archive does not contain libpng, X11, GDI+, or the other libraries it calls,
and manual link order differs by toolchain.

Consumer executables can be built in-tree, like `vision`, from a parent
project that adds the Native source target, or against a tag-release SDK's
standalone CMake package described below.

Portable applications define `program(int, char **)`. The selected backend
provides the actual process entry point and calls `program()` after its native
startup work.

## Prebuilt SDK packages

Numeric tags such as `v1.2.3` produce one archive per target, including
separate direct GEM/gemd archives and an Intel x86_64 macOS archive. Download the
matching `native-<tag>-<target>-sdk.tar.gz` and verify its `.sha256` sidecar.
Extract it and pass the extracted root as `CMAKE_PREFIX_PATH`:

```cmake
find_package(Native CONFIG REQUIRED)
add_executable(my_application main.cpp)
target_link_libraries(my_application PRIVATE Native::Native)
```

For a Haiku cross-build, pass `-DNative_DIR=<sdk>/lib/cmake/Native` instead;
the toolchain restricts ordinary package searches to its target sysroot.

The SDK contains Native's public headers, Release static library, direct
dependency libraries and their non-OS runtime closure, a relocatable CMake
package, notices and `manifest.json`. It propagates C++20 and the backend
link requirements, including Windows Common Controls manifest resources.
No demo, Vision, test executable, compiler or private toolkit header is
packaged. Use a compatible C++ compiler/ABI and target SDK; the Windows
package is MinGW-w64, not MSVC. `manifest.json` identifies the build compiler
and target. Each archive is checked by linking a relocated consumer.

For runtime deployment, put the packaged `lib/` on the target library search
path (for example Linux `LD_LIBRARY_PATH`) or integrate it into your
application's loader layout. Windows uses `bin/*.dll` beside the executable
and requires x64 Windows App Runtime 1.8 for WinUI; its bootstrap is included.
OS runtimes/frameworks, desktop/display services, graphics drivers, fonts,
GTK schemas/themes/GtkSourceView data and GEM resources/server remain target
prerequisites. Optional Haiku OSMesa is installed on the target. These are
SDK archives, not complete desktop distributions. Follow the backend
deployment sections below and the archive's `README.txt` and manifest.

See [SDK releases](../book-of-native/BUILD-SYSTEM.md#sdk-releases) for the
workflow matrix and packaging implementation.

## Reproducible Docker builds

Linux hosts can drive all Linux toolkit builds and the Windows and Haiku
cross-builds through the repository's Docker images. Configure the host
control tree once:

```bash
cmake -S . -B build/cmake \
  -DCMAKE_BUILD_TYPE=Release
```

Then select a target:

```bash
cmake --build build/cmake --target docker-wayland
cmake --build build/cmake --target docker-elementary
cmake --build build/cmake --target docker-x11
cmake --build build/cmake --target docker-sdl2
cmake --build build/cmake --target docker-openmotif
cmake --build build/cmake --target docker-openlook
cmake --build build/cmake --target docker-wmaker
cmake --build build/cmake --target docker-gemix
cmake --build build/cmake --target docker-gemix-gemd
cmake --build build/cmake --target docker-win
cmake --build build/cmake --target docker-haiku
```

The control build type is forwarded to the backend build. The images and
outputs are:

| Target | Docker image | Output |
| --- | --- | --- |
| `docker-wayland` | `native-wayland-sdk:24.04` | `build/linux-wayland/src/vision` |
| `docker-elementary` | `native-wayland-sdk:24.04` | `build/linux-elementary/src/vision` |
| `docker-x11` | `wischner/gcc-x86_64-linux-x11:latest` | `build/linux-x11/src/vision` |
| `docker-sdl2` | `wischner/gcc-x86_64-linux-sdl:latest` | `build/linux-sdl2/src/vision` |
| `docker-openmotif` | `wischner/gcc-x86_64-linux-motif:latest` | `build/linux-openmotif/src/vision` |
| `docker-openlook` | `native-openlook-sdk:3` | `build/linux-openlook/src/vision` (run through `scripts/linux/toolkit-session-run.sh openlook`) |
| `docker-wmaker` | `native-wmaker-sdk:1` | `build/linux-wmaker/src/vision` (run through `scripts/linux/toolkit-session-run.sh wmaker`) |
| `docker-gemix` | `wischner/gcc-x86_64-gemix:latest` | `build/linux-gemix/src/vision` |
| `docker-gemix-gemd` | `wischner/gcc-x86_64-gemix:latest` | `build/linux-gemix-gemd/src/vision` |
| `docker-win` | `native-windows-winui-sdk:24.04` (built by `docker-win-sdk`) | `build/windows-mingw-w64/src/vision.exe` |
| `docker-haiku` | `wischner/gcc-x86_64-haiku:1.1.0` | `build/haiku/src/vision` |

The Docker image supplies build dependencies only. It does not make its shared
libraries appear on an end user's machine.

OPEN LOOK uses local `native-openlook-sdk:3`, built automatically by
`docker-openlook-sdk` from pinned SDK 1.7.0 plus menu-spacing,
button-caption and text-scroll-bounds patches. Command captions use the SDK
`olgx_draw_button_aligned()` API with horizontal and vertical centering.
Use matching XView/OLGX runtime libraries and fonts when deploying;
rebuilding Native alone does not upgrade
an installed toolkit. F5 and standalone Docker sessions use the same
versioned image. Reconfigure existing control trees to migrate the
stock image defaults, then rebuild and restart sessions.

## Deployment summary

| Target | Application payload | Runtime that must be present |
| --- | --- | --- |
| Linux GTK Wayland | Executable and assets | Compatible GTK 4.14/GtkSourceView, GLib/GIO, Pango/Cairo, fonts, themes/icons, image/compiler runtimes and a Wayland session |
| elementary OS | Executable and assets | GTK Wayland runtime above, Granite 7 and required GSettings schemas, including `org.gnome.desktop.interface` |
| Linux X11 | Executable and assets | X11, Xaw7, Xt, pixman, Xrandr, PNG/JPEG, and GCC runtime; in-process Athena file chooser |
| Linux SDL2 | Executable and assets | SDL2, X11, PNG/JPEG, GCC runtime; SDL2_ttf, Fontconfig configuration and installed fonts for scalable stock text |
| Linux OpenMotif | Executable and assets | Xm, Xt, X11, PNG/JPEG, and GCC runtime |
| Linux OPEN LOOK | Executable and assets | XView, OLGX, libtirpc, X11/Xrandr, PNG/JPEG, and GCC runtime |
| Linux Window Maker | Executable and assets | WINGs, WUtil, wraster, Pango/Xft, Fontconfig/Freetype, X11/Xrandr, PNG/JPEG, and GCC runtime |
| Linux GEMix | Executable, assets, and matching GEMix/Rasta runtime when it is not installed system-wide | AES, VDI, Rasta resources, PNG/JPEG, and GCC runtime |
| Windows MinGW/WinUI | Executable, assets, three matching MinGW runtime DLLs and App SDK bootstrap DLL | Windows system DLLs, GDI+ and x64 Windows App Runtime 1.8 |
| Haiku | Executable or Haiku package and assets | Haiku Be, Tracker, Translation, and root system libraries; optional Mesa OSMesa for GLSL |
| macOS | Complete `.app` bundle and assets | macOS system frameworks |

For Linux packages, “must be present” normally means declaring a package
dependency. For a self-contained archive, it means bundling the permitted
non-system libraries and configuring the loader to find them. The detailed
sections below name the direct links and observed runtime libraries.

## Release and debug runtimes

Hosted GCC Debug builds enable AddressSanitizer and UndefinedBehaviorSanitizer
when `NATIVE_ENABLE_DEVELOPER_CHECKS` is on. Those builds require the matching
`libasan` and `libubsan` at runtime and are for development. Build distributed
binaries with `CMAKE_BUILD_TYPE=Release`; sanitizer runtimes are then absent.

Native itself is a static library. A normally linked application therefore
ships no separate `libnative` file, but it still depends on the backend's
shared libraries. Always inspect the final artifact built in the release
environment:

```bash
readelf -d build/linux-x11/src/vision
objdump -p build/windows-mingw-w64/src/vision.exe
otool -L build/macos-release/src/vision.app/Contents/MacOS/vision
```

On Linux, `ldd` gives a convenient resolved view on a compatible build host.
Package against the oldest distribution ABI you intend to support. Exact
SONAME versions, especially libjpeg and the C++ runtime, follow the build
image and target distribution.

### Static and shared parts of the link

Only Native and two small SDK archives are linked statically. Toolkit, GEM
and image libraries remain shared libraries that the application loads at
run time:

| Backend | Shared libraries the application loads | Static archives linked into the application |
| --- | --- | --- |
| GEM through gemd | `libgem.so` | `libnative.a`, `libgemctl.a` (GEM SDK controls, shipped only as an archive) |
| GEM direct | `libaes.so`, `libvdi.so`, `librasta.so` | `libnative.a`, `libgemctl.a` |
| X11/Athena | `libXaw`, `libXt`, `libX11`, `libXext`, `libXrandr`, `libSM`/`libICE`, `libpixman` | `libnative.a` |
| SDL2 | `libSDL2`, `libSDL2_ttf`, `libfontconfig`, X11 libraries | `libnative.a` |
| Motif/CDE | `libXm`, `libXt`, `libX11`, `libXext` | `libnative.a` |
| OPEN LOOK | `libxview`, `libolgx`, `libtirpc`, X11 libraries | `libnative.a` |
| Window Maker | `libWINGs`, `libwraster`, `libWUtil`, Pango/Xft, Fontconfig/Freetype, GLib | `libnative.a` |
| GTK Wayland, elementary | `libgtk-4`, `libgtksourceview-5`, Pango/Cairo, GLib/GIO; elementary adds `libgranite-7` and `libgee` | `libnative.a` |
| Windows | Win32, Common Controls, GDI+, OLE, OpenGL and WinRT system DLLs, plus `libstdc++-6.dll`, `libgcc_s_seh-1.dll` and `libwinpthread-1.dll` | `libnative.a` |
| Haiku | `libbe`, `libtracker`, `libtranslation`, `libmedia`, `libroot` | `libnative.a`, `libcolumnlistview.a`, `libshared.a` (Haiku SDK archives) |
| macOS | AppKit, QuartzCore, Foundation, CoreFoundation, CoreGraphics, ImageIO, UniformTypeIdentifiers and OpenGL frameworks | `libnative.a` |

Every Linux backend also loads `libpng16`, `libjpeg` and `libz`. Windows
decodes images with GDI+, Haiku with the Translation Kit, and macOS with
ImageIO. The MinGW runtime DLLs and the Windows App SDK bootstrap DLL ship
beside the executable. On Haiku, Mesa OSMesa is optional and is loaded only
when a GLSL program runs.

A Release `libnative.a` is about 6 MB on every backend. Most of that is
symbol and relocation data, which the linker needs but which never reaches a
stripped executable. It holds about 2 MB of code and data, and an application
links only the parts it references.

## Linux dependencies shared by all toolkits

The six original Linux selections require:

- CMake 3.20 or newer and a C++20 compiler.
- `pkg-config` where the selected toolkit CMake file uses it.
- libpng development headers and library.
- libjpeg development headers and library.

The common Linux layer links `PNG::PNG` and `JPEG::JPEG`. A dynamically linked
release must have the compatible libpng and libjpeg SONAMEs, and libpng also
requires zlib. Normal GCC runtime requirements include libstdc++, libgcc,
libc, and libm.

For a distribution package, declare these runtime packages instead of copying
random `.so` files from the build container. For a self-contained packaging
format, bundle the permitted non-base libraries using that format's loader and
RPATH rules, and verify the result on a clean target system.

## Linux X11 with Athena Widgets

### Compile

Use the reproducible Docker SDK target:

```bash
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --target docker-x11
```

The build requires the CMake X11 package plus these `pkg-config` modules:

- `xaw7`
- `xt`
- `pixman-1`
- `xrandr`

On Debian-family systems, the corresponding development packages are commonly
`libx11-dev`, `libxaw7-dev`, `libxt-dev`, `libpixman-1-dev`,
`libxrandr-dev`, `libpng-dev`, and `libjpeg-dev`. Package names vary by
distribution; the CMake and `pkg-config` names above are authoritative.

### Link libraries

The `native` target links:

- Xlib from `find_package(X11)`.
- Athena Widgets (`Xaw7`) and Xt.
- pixman-1 and Xrandr.
- libpng and libjpeg.

Xaw and Xlib bring in their normal X11 support libraries. The current
GCC-linked artifact resolves `libX11`, `libXext`, `libXaw.so.7`, `libXt`,
`libpixman-1`, `libXrandr`, `libSM`, and `libICE`, in addition to the common
Linux libraries.

The repository's X11 F5 profile runs the Docker-built program under GDB in
a monochrome TWM desktop inside Xephyr. The launcher picks a free nested
display, loads display-local resources and cleans up that session when GDB
ends. This is a development setup, not a requirement for distributed X11
applications. See [Build System](../book-of-native/BUILD-SYSTEM.md#monochrome-x11-runtime-session)
for the scaled session and standalone launch command.

### Distribute

The target system must provide:

- The compatible X11, Xaw7, Xt, pixman, and Xrandr shared libraries.
- The common libpng, zlib, libjpeg, and compiler runtime libraries.
- A working X server and desktop session.

The Athena backend uses native Xaw menu, button, check, radio, list, and text
widgets. Those widget libraries are runtime requirements, not code copied into
the application. Declare the dependencies in an RPM/DEB package or include
them through the chosen self-contained Linux packaging format.

## Linux SDL2

### Compile

Use the reproducible Docker SDK target:

```bash
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --target docker-sdl2
```

The build requires SDL2 development files and X11 development files.
SDL2_ttf is optional: CMake uses it when found and otherwise enables the
built-in bitmap stock-font fallback. Fontconfig is also optional and discovered
through pkg-config; stock-role lookup calls its C API directly. Without it,
explicit font paths are tried and missing stock faces use the bitmap fallback.
Typical Debian-family packages are libsdl2-dev, optional libsdl2-ttf-dev and
libfontconfig1-dev, libx11-dev, libpng-dev and libjpeg-dev.

For normal scalable stock text, include both optional font development
dependencies in the **SDK that configures Native**. A successful build alone
does not establish that they were enabled. Installing only the `fontconfig`
command-line tools on the host does not provide the SDK's headers, library,
or `fontconfig.pc` metadata.

Portable fonts created from a file or memory do not depend on SDL2_ttf; they
use Native's vendored TrueType rasterizer.

### SDL2 font preflight

Before configuring, check discovery inside the selected SDK (use the same
image override as the build if one is configured):

```bash
docker run --rm wischner/gcc-x86_64-linux-sdl:latest \
  pkg-config --modversion SDL2_ttf fontconfig
```

Fontconfig discovery requires `pkg-config`. SDL2_ttf can alternatively be
found through its CMake package. If this probe fails, inspect those discovery
paths and correct the SDK rather than treating a bitmap build as equivalent.
In a Debian-family SDK, the relevant development packages are
`libsdl2-ttf-dev` and `libfontconfig1-dev`, in addition to `pkg-config`.
After configuring, inspect the SDL2 `font.cpp` entry in the target tree's
`compile_commands.json` (or its verbose build command). It must contain both
`HAVE_SDL2_TTF` and `HAVE_FONTCONFIG` for the normal stock-font path. These are
private definitions set by dependency detection, not user-facing CMake options.
Correcting a missing dependency requires reconfiguration and rebuilding.

On the destination, provide the linked SDL2_ttf and Fontconfig libraries and
their dependencies, Fontconfig's configuration, and readable sans/monospace
font files, such as those supplied by `fonts-dejavu-core` on Debian-family
systems. Choose a suitable licensed font package for the destination. In that
runtime environment, use Fontconfig tools when available:

```bash
fc-match -f '%{file}\n' sans
fc-match -f '%{file}\n' monospace
```

Check that the returned files exist and are readable under the packaged
application's environment. For private runtimes, configure Fontconfig to find
the bundled configuration and fonts; copying `libfontconfig` alone is
insufficient. Refresh font caches with the destination's tools when installing
fonts, rather than shipping caches with paths into the build container.

Finally, run the application and inspect its stock roles, including system,
control and fixed text. `font_t::stock(role).spec().family` reports
`Built-in Bitmap` when the SDL2 fallback is selected; `valid()` alone does not
distinguish that supported fallback from a loaded scalable font. Check actual
rendering as well: the family field records the requested pattern, not
necessarily the installed face chosen by Fontconfig. A missing library that
was linked at build time can prevent startup altogether. Missing font data or
configuration can instead leave the application using bitmap text.

Keep bitmap-only builds available when deliberately requested. Record that
choice and its visual limitation in the handoff. Portable file/memory fonts
use a separate path and do not demonstrate stock-font readiness.

### Link libraries

The `native` target links:

- SDL2.
- Xlib, used for full X11 clipboard integration.
- SDL2_ttf only when it was detected while configuring.
- Fontconfig only when its pkg-config target was detected.
- libpng and libjpeg.

The CMake link command also receives the X11 support libraries reported by
`FindX11`, commonly Xext, SM, and ICE. Linker `--as-needed` behavior can drop
unused support libraries. Inspect the packaged artifact for the actual
dependency closure, including SDL2_ttf and Fontconfig when enabled.

### Distribute

The target system must provide:

- A compatible SDL2 shared library.
- X11 client libraries used by the clipboard backend.
- SDL2_ttf and Fontconfig when detected at build time, including their
  transitive runtime dependencies.
- Fontconfig configuration and usable installed or bundled sans/monospace
  fonts for scalable stock text; retain licenses for bundled fonts.
- The common libpng, zlib, libjpeg, and compiler runtime libraries.

SDL2 open, save and folder dialogs use Native's themed in-process filesystem
browser. Do not bundle an external chooser helper: no Zenity/KDialog process is
launched, and its absence does not cancel the dialog. Athena likewise uses its
own Xaw browser. Both accept the shared normalized file-filter patterns.

SDL selects its video driver at runtime. Full cross-application image
clipboard support is available with the X11 driver. On another SDL video
driver, the PNG fallback remains available only inside the current process.

## Linux OpenMotif

### Compile

Use the reproducible Docker SDK target:

```bash
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --target docker-openmotif
```

The build requires X11, Xt, and Motif development files. Xt is located through
`pkg-config`; Motif is found by CMake's `FindMotif` module. A typical
Debian-family set is `libx11-dev`, `libxt-dev`, `libmotif-dev`, `libpng-dev`,
and `libjpeg-dev`.

### Link libraries

The `native` target links:

- Xlib.
- Motif (`Xm`) and Xt.
- libpng and libjpeg.

The current artifact resolves `libXm.so.4`, `libXt`, `libX11`, `libXext`,
`libSM`, and `libICE`, plus the common Linux libraries.

### Distribute

The target system must provide compatible Motif, Xt, and X11 shared libraries,
the common image and compiler runtimes, and an X server. File selection uses
`XmFileSelectionBox`, so Zenity and KDialog are not required.

Motif's shared-library ABI and package name vary across OpenMotif and operating
system releases. Resolve the exact dependency from the release executable on
the oldest supported target rather than assuming `libXm.so.4` everywhere.

## Linux OPEN LOOK with XView

### Compile

Use the reproducible Docker SDK target:

```bash
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --target docker-openlook
```

CMake uses the `xview` and `olgx` `pkg-config` modules when available, and
falls back to standard system include and library discovery for Tribblix. It
also requires the `xrandr` module and the CMake X11 package. XView requires
libtirpc headers on current Linux systems. The reference image installs the
historical toolkit below `/usr/openwin`, publishes its include and library
paths through those modules, and supplies GCC 11 with C++20 support. It is the
authoritative build environment when a host distribution has no maintained
XView packages.

The maintained F5 profile builds with `docker-openlook` and runs GDB in the
same image through `openlook-xephyr`, with Xephyr and olwm supplied by the
image. Run without a debugger using:

```bash
./scripts/linux/toolkit-session-run.sh openlook ./build/linux-openlook/src/vision
```

### Link libraries

The `native` target links:

- XView and OLGX.
- Xlib and Xrandr.
- libtirpc through the XView package metadata.
- libpng and libjpeg through the common Linux image layer.

The current executable directly resolves `libxview.so.1`, `libolgx.so.1`,
`libtirpc.so.3`, `libX11.so.6`, `libXrandr.so.2`, `libpng16.so.16`, and
`libjpeg.so.8`. Their dependency closure brings in Xext, Xrender, XCB, Xau,
Xdmcp, RPC authentication libraries, zlib, and the normal compiler runtime.
Inspect the Release artifact because exact SONAMEs follow the target
distribution.

Application code still includes only `<native.h>`. XView, OLGX, Xlib, and
libtirpc headers are private backend build dependencies and must not appear in
the portable application interface.

### Distribute

The target installation must provide ABI-compatible XView, OLGX, libtirpc,
X11/Xrandr, PNG/JPEG, zlib, and compiler runtime libraries, plus a working X
server. Install the libraries through distribution packages when possible;
otherwise bundle the permitted non-system libraries under an application
loader path and include their licenses. Do not copy a random subset of
`/usr/openwin/lib`: verify the final dependency closure with `ldd` on a clean
target.

Any ICCCM window manager can host the application. Distribute OpenWindows
`olwm` when the complete OPEN LOOK desktop behavior is required. The backend
uses native XView Panel controls, OpenMenu menus, `File_chooser`, and Selection
objects, and OLGX theme primitives. It does not require Zenity or KDialog.
Historical Lucida X server fonts are optional; when they are unavailable the
backend installs compatible core-font resource fallbacks before creating
XView controls.

## Linux Window Maker with WINGs

### Compile

Use the reproducible Docker SDK target:

```bash
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --target docker-wmaker
```

CMake requires the `WINGs` and `xrandr` `pkg-config` modules and the CMake X11
package. The reference image contains Window Maker 0.96, the WINGs, WUtil, and
wraster headers and shared libraries, and the Pango/Xft font stack used by
that WINGs build. It is the reproducible environment when a host distribution
does not package the WINGs development files separately.

The `docker-wmaker-sdk` prerequisite builds the pinned WINGs lifetime fixes
into `native-wmaker-sdk:1`; `docker-wmaker` builds it automatically.
The **Linux Window Maker, Xephyr** F5 profile builds with `docker-wmaker`
and starts GDB in the same image using `window-maker-xephyr`. The image
supplies Xephyr and Window Maker. Run the compiled program directly with:

```bash
./scripts/linux/toolkit-session-run.sh wmaker ./build/linux-wmaker/src/vision
```

### Link libraries

The `native` target links:

- WINGs, WUtil, and wraster through the `WINGs` package metadata.
- Xlib and Xrandr.
- libpng and libjpeg through the common Linux image layer.

The current artifact directly resolves `libWINGs.so.3`, `libWUtil.so.5`,
`libwraster.so.6`, `libX11.so.6`, `libXrandr.so.2`, `libpng16.so.16`, and
`libjpeg.so.8`. The WINGs closure also includes Pango, Xft, Fontconfig,
Freetype, HarfBuzz, GLib, and supporting X11 libraries. The reference wraster
build enables several foreign image loaders, including ImageMagick, TIFF,
WebP, GIF, and XPM; those libraries therefore also appear in its runtime
closure even though Native decodes its portable PNG and JPEG images directly.
Inspect the Release executable because these optional wraster dependencies
depend on how Window Maker was built.

### Distribute

The target system must provide ABI-compatible WINGs, WUtil, wraster,
X11/Xrandr, font-stack, image-codec, and compiler runtime libraries. Declare
the complete closure reported by the packaged Release executable, or bundle
the permitted non-system libraries with suitable loader paths and licenses.
Do not copy only the three Window Maker libraries from the build image: their
font and image-loader dependencies are required as well.

The Window Maker executable itself is not needed merely to load WINGs, and an
ICCCM window manager can host the application. Install Window Maker when the
intended desktop behavior and decoration are part of the product. The backend
uses native WINGs windows, command/switch/radio buttons, lists, text widgets,
scrollers, standard open/save panels, and selection handlers. Application
menus use a persistent context-style popup because the WINGs popup button is a
press-drag selector rather than a normal desktop menu. Custom theme primitives
use WINGs colors, fonts, relief, and indicator pixmaps; the reference Window
Maker session also aligns the base panel gray to its inactive-title gray.
Zenity and KDialog are not required.

## Linux GEMix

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

### Compile

Use the reproducible Docker SDK target:

```bash
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --target docker-gemix
```

In addition to the common Linux dependencies, `pkg-config` must resolve:

- `gemix-aes >= 1.0.0`
- `gemix-vdi >= 1.0.0`

### Link libraries

The `native` target links the GEMix AES and VDI libraries selected by those
modules, plus libpng and libjpeg. The current Docker artifact resolves
`libaes.so`, `libvdi.so`, and `librasta.so`, together with the common Linux
libraries.

The separate `docker-gemix-gemd` target selects `GEMIX_USE_GEMD=ON` and
links `libgem` instead of AES/VDI. It requires a matching `gemd` server;
the **GEM, Rasta@SDL2** debug configuration starts the server and the
image-provided SDL2 Rasta viewer automatically inside the Docker container.
The viewer and server use 32-bit output with inversion off so AES chrome
and portable content share white paper and black ink. Closing the viewer
terminates the owned debugger, Vision and server session.
The local GEMix launch configuration and host-checkout runner are removed.
Deploy `libgem` and its runtime dependencies to the client, and AES/VDI/Rasta
and resources to the server. Both processes must see the same file-selector
and clipboard paths. This changes transport, not the public Native API.

### Distribute

GEM images use the hosted SDK's BGRA overlay presenter. The direct Native CMake
target exports AES's topology hook through its link interface; use that target
when linking a static SDK so colour layers follow menus and covering windows.
The gemd build requires matching `gem_overlay_*` client/server support. Both
keep public images in RGBA and convert channels privately. See
[GEM composition and presenter limits](../book-of-native/PATTERNS-PAINTING.md#gem-colour-composition).

A runnable GEMix package must provide:

- The executable and application-owned assets.
- ABI-compatible GEMix `libaes`, `libvdi`, and Rasta runtime libraries.
- The GEMix/Rasta runtime resources and display environment supplied by the
  target installation.
- The common libpng, zlib, libjpeg, and compiler runtime libraries.

Native does not copy GEMix runtime resources out of the Docker image. Treat
the image's GEMix/Rasta distribution as a versioned runtime and deploy the
application against the matching target installation. AES supplies the file
selector; no desktop chooser process is required.

### Program icon

AES windows have no icon. The GEMix desktop instead draws a program icon
from `icons/<name>.rsc`, where `<name>` is the executable's file name without
its extension. It finds the file through the GEM resource search path:
`GEM_RESOURCE_DIR`, then the XDG data directories under `gem/`. Upstream GEM
installs its own program icons in `<datadir>/gem/icons`.

When a GEMix application's main window has an icon, Native checks the first
of those folders: `$GEM_RESOURCE_DIR/icons`, or `$XDG_DATA_HOME/gem/icons`
(default `~/.local/share/gem/icons`) when the variable is unset. If
`<name>.rsc` is missing, Native writes it from the image, using the same
32x32 monochrome conversion as `resgen`. It never replaces an existing file.
A folder it cannot write to, such as a read-only installation, is skipped
silently, and the application runs normally.

To ship the icon instead, generate it at build time. In this repository,
`scripts/cmake/native-program-icon.cmake` provides that step:

```cmake
native_add_program_icon(vision
    ${CMAKE_CURRENT_SOURCE_DIR}/assets/navigation/gear.png)
```

On GEMix it runs the SDK's `resgen icons` while building and writes
`<build>/share/gem/icons/vision.rsc`. It also installs that file into
`<datadir>/gem/icons`. Supply 32x32 art: `resgen` makes pixels with alpha
below 32 transparent and turns any channel below 224 into black. Other
backends get no build step from this function. Applications built against
a prebuilt SDK package run the same command themselves:

```bash
resgen icons -o myapp.rsc myapp.png
```

Copy the result into the target installation's program-icon folder, next to
the bundled icons.

## Windows with MinGW-w64

### Compile

Use `docker-win`. Its `docker-win-sdk` dependency builds the pinned
`native-windows-winui-sdk:24.04` image with GCC 13 and Windows App SDK 1.8
C++/WinRT projections. Equivalent SDK environments need the generated headers
and bootstrap DLL under `/opt/native-winui`, or explicit CMake cache values
for `NATIVE_WINUI_INCLUDE_DIR` and `NATIVE_WINUI_BOOTSTRAP`. Configure
inside that SDK with the repository toolchain file:

```bash
cmake -S . -B build/windows-release \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_TESTING=OFF \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/scripts/cmake/toolchain-mingw.cmake"
cmake --build build/windows-release --parallel
```

The toolchain selects `x86_64-w64-mingw32-g++` and the
`/usr/x86_64-w64-mingw32` sysroot. It needs CMake, MinGW-w64 headers and
import libraries, and a C++20-capable MinGW compiler. No libpng or libjpeg
package is used. Windows App SDK metadata and C++/WinRT
provide the actual WinUI 3 NavigationView; their pinned versions and checksums
are recorded in `scripts/windows/winui/install-sdk.py`. Wine runs only its
build-time projection generator.

### Link libraries

The `native` target links these Windows import libraries:

- `user32`
- `gdi32`
- `msimg32`
- `advapi32`
- `shell32`
- `ole32`
- `gdiplus`
- `comctl32` and `uxtheme`
- `runtimeobject` and `oleaut32`

They supply windowing and controls, graphics and alpha blending, registry font
enumeration, shell/common dialogs, COM clipboard services, and PNG/JPEG
codecs, themed common controls and WinRT activation.

### Distribute

Ship `vision.exe`, or the renamed application executable, plus its
application-owned data. Do not copy Windows system DLLs. Windows provides
`KERNEL32.dll`, `USER32.dll`, `GDI32.dll`, `MSIMG32.dll`, `ole32.dll`,
`gdiplus.dll`, `msvcrt.dll`, and any shell components used by the program.

The current MinGW build uses the shared compiler runtime. Place these three
DLLs beside the executable, or install them through the application's runtime
installer:

- `libstdc++-6.dll`
- `libgcc_s_seh-1.dll`
- `libwinpthread-1.dll`

The SDK build also stages `Microsoft.WindowsAppRuntime.Bootstrap.dll` beside
the application. Ship that DLL and install x64 Windows App Runtime 1.8 in the
guest; do not copy framework files from the Windows package directory. The
normal VM preparation script checks the installed runtime.

Locate the exact copies belonging to the compiler that built the executable:

```bash
x86_64-w64-mingw32-g++ -print-file-name=libstdc++-6.dll
x86_64-w64-mingw32-g++ -print-file-name=libgcc_s_seh-1.dll
x86_64-w64-mingw32-g++ -print-file-name=libwinpthread-1.dll
```

Recheck every release with `objdump -p`; changing toolchain flags can add,
remove, or statically link compiler runtimes. The maintained F5 workflow
deploys the Docker-built executable and these runtime DLLs to the native
Windows 11 VM (`Windows 11, VM` F5 profile, `ssh whiskey`), with an
interactive desktop debug server and SSH tunnel. Preparation uses host Python
3.11+ to send changed files, keeps the full local executable for symbols and
caches loaded Windows DLLs under `build/windows-vm/` for repeat launches.
Neither execution nor debugging uses Wine. See
[Windows VM Runtime](../../notes/WINDOWS-VM-RUNTIME.md) for the one-time guest
setup and debugger lifecycle.

## Haiku

### Compile

Use the reproducible Docker SDK target:

```bash
cmake -S . -B build/cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build/cmake --target docker-haiku
```

The toolchain locates `x86_64-unknown-haiku-g++` and asks it for the matching
sysroot. The documented workflow cross-builds in Docker and deploys to Haiku for
runtime checks.

### Link libraries

The `native` target links:

- `be` for the Application/Interface Kit.
- `tracker` for standard file panels.
- `translation` for image codecs.

The current cross-built executable reports runtime dependencies on
`libbe.so`, `libtracker.so`, `libtranslation.so`, and `libroot.so` only.

### Distribute

The **Haiku, VM** F5 profile uses `ssh hotel` for readiness, deployment and
GDB transport; its libvirt domain remains `Haiku`.

Copy the executable and application-owned assets to an ABI-compatible Haiku
installation, or place them in a Haiku package. The four libraries above are
operating-system components and should be required from Haiku rather than
copied beside the program. Build against the oldest Haiku ABI supported by the
application and verify the executable on a clean target system.

Fonts, controls, clipboard, file panels, and PNG/JPEG translation are supplied
through the Haiku system kits. No separate toolkit or codec library is shipped
with the application.

## macOS

The macOS remote build checks Apple Command Line Tools and CMake before
source synchronization, including `~/Applications/CMake.app` in its search
path. CMake probes `std::jthread`/`std::stop_token` and enables libc++
`-fexperimental-library` on Apple SDKs only when required.

### Compile

Build shared C++ with GCC/Docker first, then use the configured remote Mac
with CMake, Apple Command Line Tools, and the Apple SDK:

```bash
./scripts/macos/remote/build.sh
```

The helper syncs sources and creates the Debug application bundle at
`build/macos-debug/src/vision.app` on VM `mike` (password-free `ssh mike`).
VS Code exposes **macOS, VM** with LLDB. Remote overrides and desktop/debugger setup
are described in the [macOS runtime note](../../notes/MACOS-REMOTE-RUNTIME.md).

### Link libraries

The `native` target links these system frameworks:

- AppKit
- Foundation
- CoreFoundation
- CoreGraphics
- ImageIO
- UniformTypeIdentifiers

They provide windows and controls, fonts and drawing, pasteboards and panels,
and PNG/JPEG codecs.

### Distribute

Distribute the complete `.app` bundle, not only its Mach-O executable. Keep
application-owned fonts, images, and other resources inside the bundle.
Apple's system frameworks are provided by macOS and must not be copied into
the application.

The current CMake target creates the basic bundle but does not install
application resources, sign it, notarize it, or build an installer. A release
pipeline must add the resources and perform the signing and packaging required
by its chosen distribution channel. If later code links a third-party dynamic
library, embed that library in the bundle and update its install names; none
is required by the current Native macOS backend.

## Final deployment checklist

For every backend:

1. Build `Release` with the same toolchain and oldest ABI intended for users.
2. Run the automated tests in that build tree when the target can execute
   them.
3. Inspect the final executable's dynamic dependency list.
4. Test on a clean target without development packages or build-container
   mounts.
5. Ship the executable or application bundle and all application-owned assets.
6. Bundle or declare every non-system runtime dependency listed above.
7. Exercise menus, controls, both file dialogs, PNG and JPEG, installed and
   embedded fonts, clipboard text and images, and single-line and multiline
   editing on the packaged result.

Return to the [manual contents](../PROGRAMMING-NATIVE.md), or continue with
the [Book of Native](../BOOK-OF-NATIVE.md) for backend implementation details.

## Native as a CMake dependency

A parent project can `add_subdirectory()` the Native checkout and link its
`native` target. The dependency build configures the library, without Vision,
Native tests or host Docker orchestration. The parent supplies its own
application `program()` and backend selection/toolchain and runs its build
inside the corresponding Docker image, mounting both source checkouts.
Alternatively, use the [prebuilt SDK](#prebuilt-sdk-packages) and link
`Native::Native`. Do not reproduce Native's toolkit,
codec or audio link closure in the application. Non-SDL Linux sound loads
`libasound.so.2` at runtime; missing ALSA/default output is reported by
`audio_out::open() == false`. Windows uses WASAPI, macOS links AudioToolbox,
and Haiku links the media kit. Audio dependencies remain private to Native.

Programmable image-shader packages are generated once with the optional
standard-library Python 3 tool `scripts/shaders/package.py`. Distribute the same
`.nshader` file for every backend, or embed its bytes and decode them. The
implemented CPU profile needs no GPU SDK, target-specific shader compiler or
runtime translator. Ordinary Native builds already compile its shared executor.
Package/profile limits and fallback are documented in
[Portable image shaders](20-IMAGE-SHADERS.md).

Vision's CRT terminal acceptance mode loads external shader/font assets from
`retro-terminal/` beside the binary (or `--terminal-assets PATH`). CMake copies
that directory; Windows VM and Haiku VS Code deployment also include it. Retain
the GPL shader sources/license and CC-BY-SA font attribution/license described
in its asset README. Python packages these developer assets; Qt is not needed
at runtime. The library itself does not embed them.


## AmigaOS qualification status

The eleven backend selections do not include AmigaOS. The
separate `docker-amiga-check` target checks the proposed 3.1/m68k compiler
runtime and currently fails for C++20 threading and filesystem support. It
creates no `native` archive, Vision executable, application link target or
deployable Amiga package. See [Build system](../book-of-native/BUILD-SYSTEM.md)
and [ADJUST.md](../../ADJUST.md) for the check and measured prerequisites.

### Haiku GLSL runtime selection

The portable CPU shader profile has no OpenGL dependency. The separate GLSL
profile loads the optional OSMesa runtime at first use; Mesa development files
are not needed by the cross-build. The tested Haiku Mesa 22.0.5 package supplies
libOSMesa.so.8. Its llvmpipe vertex JIT faults on the configured VM; select
GALLIUM_DRIVER=softpipe in the launching process for verified execution.
The Haiku F5 profile and GLSL test environment use this setting. An unsupported
runtime reports a diagnostic/fallback instead of assuming shader availability.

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

The `WAYLAND` and `ELEMENTARY` selections both require GTK 4.14.x,
GtkSourceView 5.12, GLib/GIO, Cairo/Pango/HarfBuzz, xkbcommon, Fontconfig,
PNG/JPEG and EGL/Mesa. `ELEMENTARY` additionally links Granite 7.4 through
its C ABI. Applications continue to use only the pure C++ public API.

| Target | SDK image | Program |
| --- | --- | --- |
| `docker-wayland` | `native-wayland-sdk:24.04` | `build/linux-wayland/src/vision` |
| `docker-elementary` | `native-wayland-sdk:24.04` | `build/linux-elementary/src/vision` |

Both Docker targets depend on `docker-wayland-sdk`, which builds the local
image from `scripts/linux/wayland/Dockerfile`, including the elementary OS 8
stylesheet and icons. Build them through `build/cmake` like the other Docker
targets. **Linux GTK4, Wayland** forwards the host Wayland and available
D-Bus sockets without X11/Xauthority. **Elementary OS, VM** deploys to
`ssh echo` and uses its installed desktop theme. It is the only elementary
F5 profile.

Deploy with the same GTK/Granite/GtkSourceView major ABIs and native theme
assets. Top-level placement belongs to the compositor. See the book's
[Build System](../book-of-native/BUILD-SYSTEM.md#gtk-414-wayland-and-elementary-os)
for pinned SDK provenance and headless Weston commands, and the feature matrix
for advanced-table/custom-paint and interactive desktop acceptance limits.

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


## Picker dependencies

The existing Windows common controls and AppKit frameworks provide the
native date/time pickers. Haiku's adapter additionally links the SDK's
`libshared` and `localestub` and uses its private shared-kit DateTimeEdit
header; these details stay out of application source. The cross SDK contains
the required libraries.

GraniteTimePicker requires the `org.gnome.desktop.interface` GSettings
schema from `gsettings-desktop-schemas`. Both the shared Wayland Docker SDK
and an elementary desktop supply it. A minimal private runtime must preserve
this installed schema; merely copying the Granite shared object is insufficient.
GTK renders SVG icon themes, including `standard_icon` command artwork, through
the gdk-pixbuf SVG loader from `librsvg2-common`. Desktops install it; the SDK
image includes it for tests.

## Destination checks for emulator-style applications

A linked application still needs runtime dependency closure on its destination.
For GTK/elementary, stage the required GtkSourceView runtime when it is absent
from that desktop, use a relocatable loader path, include its notices, and
verify its transitive dependencies. Do not copy the SDK's whole system library
tree over the destination. Native's SDL2 CMake detection supports both
`FindFontconfig` and pkg-config; private compile definitions in the consumer
are unnecessary.

Test shader activation after the first paint. Windows Basic Display Adapter
alone does not provide the required OpenGL 3.3 context. If distributing an
optional application-local Mesa runtime, pin and verify it, carry its licenses,
and test that exact package. Do not replace the Windows system OpenGL DLL.
The [CPC acceptance record](../../notes/CPC-UAT.md) distinguishes the VM runtime
fix from library changes and records remaining coverage limits.

## Resource packs

`native::resources` loads named, typed assets and selects variants using the
compiled Native backend profile. Applications can request an icon without
knowing their platform. Create a UTF-8 JSON manifest beside your artwork:

```json
{
  "version": 1,
  "resources": [
    {
      "name": "assets.icons.platform-icon",
      "type": "icon",
      "variants": [
        { "file": "icons/generic.png" },
        { "file": "icons/mono-16.png", "when": {
          "color": "monochrome", "size": 16
        } },
        { "file": "icons/gem-16.png", "when": {
          "toolkit": "gemix", "color": "monochrome", "size": 16
        } },
        { "file": "icons/windows-32.png", "when": {
          "platform": "windows", "color": "color", "size": 32
        } }
      ]
    }
  ]
}
```

Each name has one type and an unqualified default. Source paths are relative
to the manifest, irrespective of the compiler's working directory. The icon
type is metadata, not inferred from its name. Payloads are copied unchanged:
supply deliberate monochrome artwork instead of expecting the pack compiler
to convert full-color icons.

Build and run `tools/rc` using the
[Docker resource compiler commands](../book-of-native/BUILD-SYSTEM.md#resource-compiler).
Its command-line form is:

```text
rc assets/manifest.json -o build/application.resources --cpp build/application_resources.cpp
```

Use `.resources` consistently for compiled files. `.resource` is also accepted
because the reader recognizes the contents rather than the extension.
Load and decode an icon through the public API:

```cpp
auto assets = native::resources::load("application.resources");
const auto &entry = assets.get("assets.icons.platform-icon");
if (entry.type != "icon")
    throw std::runtime_error("Expected an icon resource");
auto image = native::img::decode(entry.data.data(), entry.data.size());
```

Include `<stdexcept>` when using `std::runtime_error`. The returned entry is
borrowed from `assets`; preserve that container until you finish reading the
entry. Image decoding owns its pixels independently. Normal control image
ownership rules still apply.

For explicit size or theme selection, retain Native's platform profile:

```cpp
auto context = native::resources::current_context();
context.size = 24;
context.theme = "dark";
const auto &entry = assets.get("assets.icons.platform-icon", context);
```

The v1 automatic profile covers platform, toolkit and Native's drawing color
policy; it does not detect window DPI or live theme changes. Query again when
an explicit context changes. There is no automatic icon rebinding in controls.
The [resource chapter](../book-of-native/RESOURCES.md) defines exact ranking,
limits and exceptions.

To embed, compile the generated `application_resources.cpp` into the
application, then declare and call its accessor:

```cpp
#include <native.h>
#include <span>

namespace native_embedded {
    std::span<const std::uint8_t> resource_data();
}

// Inside application initialization:
auto assets = native::resources::decode(native_embedded::resource_data());
```

This copies the pack into an owning container; no extraction or external file
is needed. Combine assets into one manifest because v1 emits a single fixed
accessor name. For cross-builds, use a hosted SDK's `rc` to generate the C++
first, then compile that file with the destination compiler. Generated outputs
belong under `build/`. When integrating generation into CMake, list the manifest
and **every source asset** in `DEPENDS` so changing artwork triggers rebuilding.
The repository's embedding test in `tests/CMakeLists.txt` demonstrates this.

Programs can also create, modify by copying entries into a new container,
and save packs directly. No CLI or JSON parsing is needed to write:

```cpp
native::resources output;
output.add({"assets.message", "text", {}, {'H', 'i', '\n'}});
output.save("application.resources");
auto bytes = output.encode(); // Same pack, for memory transport.
```

`save` validates the complete pack, then overwrites the file. Writes are not
atomic; parent directories must already exist. `resources::from_manifest(path)`
exposes the same JSON compilation used by `rc`. The API does not export JSON
manifests or unpack assets into directories.

After automated checks, follow the [UAT phase](../../uat/README.md) on the
matching desktop. OPEN LOOK builds, F5 and standalone execution use
`native-openlook-sdk:3`; old stock SDK 1/2 CMake caches migrate automatically.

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
See [configuration](../book-of-native/CONFIGURATION.md) for scopes and precedence.
