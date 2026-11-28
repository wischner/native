# The Book of Native

This book explains the Native architecture, the implementation patterns used
to preserve it, and the current build and backend status. It is the detailed
companion to the concise, normative
[Architectural Standards](../standards/ARCHITECTURE.md).

For writing applications, use [Programming Native](PROGRAMMING-NATIVE.md),
which has a control index and step-by-step programs. For AI-assisted application
work, use the [generation guide](../ai/README.md). This book is for understanding
or changing the library implementation.

The standards define what the code must do. These chapters explain why the
rules exist, how shared and backend code divide the work, and what an
implementation should look like. This is not a roadmap or a wish list. When
the architecture or code changes, the relevant chapter should be updated in
the same commit.

## Current scope (November 2026)

Top-level windows share one icon image through `app_wnd::set_icon()`, and
adapters fit it to each native size. Win32, SDL2, the X11-family toolkits and
the macOS Dock (main window only) display it. GTK Wayland/elementary and
Haiku cache it. On GEMix the main window writes a missing desktop program
icon, `icons/<stem>.rsc`, and ignores failures. `app_wnd::set_icon_text()`
sets the label shown under an iconified window, following the title when
empty; the X11-family toolkits and macOS display it. OPEN LOOK iconification is
no longer treated as closing a window. See
[top-level window icons](book-of-native/PATTERNS-WINDOWS.md#top-level-window-icons)
and the [validation record](book-of-native/FEATURE-MATRIX.md#top-level-window-icons-2026-11-25).

Owned OPEN LOOK dialogs focus the first eligible explicit tab stop when opened
or reopened, allowing immediate typing in the first ordered text field.

OPEN LOOK consumer desktop corrections cover whitespace toolbar groups,
centered choice stacks, visible menu groups and explicit native Panel keyboard
navigation. Only controls with positive tab orders receive button/choice focus
indicators; toolbar combos and menu buttons remain outside that focus cycle. See the [feature matrix](book-of-native/FEATURE-MATRIX.md#open-look-consumer-desktop-follow-up-2026-11-24)
for the focused validation and its limits.


OPEN LOOK builds, F5 and standalone launches use SDK 1.4.0 with OpenLook
v0.5.0. The Debug build, Vision feature smoke and GDB/MI startup pass;
34/39 CTests pass with existing sanitizer settings. The five failures also
reproduce against the previous SDK 1.3.1 runtime. See the
[upgrade validation](book-of-native/FEATURE-MATRIX.md#open-look-sdk-140-upgrade-2026-11-24)
for that historical run. The November 28 SDK text-scroll repair resolves the
text-resize crash: both its SDK-only regression and the full native control
runtime now pass. Tab-height and other exit-allocation limits remain separate.
The [file-dialog audit](../uat/runs/2026-11-28-file-dialogs.md) records all-backend
builds, compound-filter repairs, native dialog checks and pending visual UAT.

Images now support two eager transformations: `resize` and black-and-white
`dither`, chained left to right with `>>`. GEM direct and gemd present colour
images through their 32-bit BGRA presenter, retaining native monochrome chrome
and lazy overlay allocation. See [image filters](book-of-native/DRAWING-PRIMITIVES.md#resize-and-dither)
and [composition and limits](book-of-native/PATTERNS-PAINTING.md#gem-colour-composition).

Typed persistent configuration now has native per-user stores, implicit value
reads, assignment writes and optional timeout caches. Application identity
comes from `app::get_name()`, defaulting to the executable filename;
`app::set_name()` provides an optional stable override. Its two headless tests
pass on Linux/SDL2, GEMix, Haiku, Windows and macOS. See
[Persistent configuration](book-of-native/CONFIGURATION.md) for the contract.

The 2026-11-17 consumer patch review verifies nested Motif pane geometry and
OPEN LOOK collection positions/editor focus in their native desktop sessions.
Haiku collection-parent and settings-directory repairs are cross-build
verified; its VM was unavailable during that review. The broader OPEN LOOK
text-width crash recorded then is resolved by the November 28 SDK repair. Exact checks and limits are in the
[feature matrix](book-of-native/FEATURE-MATRIX.md).

The [2026-11-06 feature audit](book-of-native/FEATURE-MATRIX.md#cross-backend-feature-audit-2026-11-06)
checks the recent resource, canvas-input, font, toolbar and ruler additions
across every maintained build selection; all 351 registered test instances
pass with the documented runtimes. The follow-up repairs native editing,
input consumption, toolbar ownership, ruler cancellation, initial allocation,
splitter sizing and toolkit resource cleanup. The matrix records native VM
results and capability limits, including GEM's ASCII keyboard transport.
Run `vision --new-features` for the
[interactive acceptance window](programming-native/22-TOOLBARS-AND-PROPERTIES.md#new-feature-acceptance-window).
The dated records below retain their original verification scope.

The 2026-11-11 GEM follow-up verifies SDK 1.5.2 compact frames, full-width
status strips, inward borders on all toolbar edges, and table headings with
continuous bottom rules above groups that omit their top borders. Both GEM
transports pass the focused pixel and API checks recorded in the
[feature matrix](book-of-native/FEATURE-MATRIX.md).

Settings navigation and civil date/time pickers are implemented on every
maintained backend. Granite, AppKit, Win32 and Haiku use dedicated native
widgets; Windows settings navigation hosts the actual WinUI 3 NavigationView
with native search, using Windows App SDK 1.8. The other toolkits compose
existing native controls where available.
The shared contract covers stable page IDs, optional images, silent setters,
holiday/weekday restrictions, predicates and minute steps. The input/chrome
chapter explains peer ownership; the feature matrix distinguishes current
runtime assertions from cross-build evidence. Vision's `--settings` window
provides the interactive acceptance view.

The mouse extension adds client-scoped hidden policy, ordered boundary and
cancellation events, rich motion and capability-checked scoped capture. The
portable `shader_view` uses a shared programmable CPU image executor with
multipass/history and a separate optional OpenGL GLSL profile. Capabilities
reflect the live renderer, including immediately after transactional live
replacement. Failed candidates preserve the previous renderer and output.
Current per-backend build and new
runtime evidence are recorded separately in the feature matrix.


- Generic GTK Wayland passes 20/20 headless tests after the picker, combo,
  disclosure and close-lifetime fixes. Its native runtime fixture also exits
  normally on the host Wayland desktop, with 120 theme pixel comparisons.
- GTK 4.14 Wayland and elementary OS adapters are separately buildable and
  exercised under headless Weston (20/20 tests each), including the actual
  elementary stylesheet. The elementary OS 8.1 Pantheon desktop also passes
  focused native control checks and the table/combo/splitter/border walkthrough. The generic VM recheck hit
  GTK/compositor initialization timeouts; all three affected fixtures passed
  focused reruns after recovery, as documented in the VM note. They use
  native GTK controls and Granite 7
  C interfaces, with the advanced-table and interactive desktop
  limits listed in the feature matrix. Manual desktop acceptance limits are
  recorded in
  the [VM note](../notes/ELEMENTARY-VM-RUNTIME.md).
- Runtime-tested in this project workflow:
  - Linux X11 backend: 21/21 tests under Xvfb and TWM, including native
    modal panels, editable fields, date calendars and scrollbar input
  - Linux SDL2 backend: 27/27 tests, including queued control input,
    editable combo/picker fields, completion acceptance, table modifiers,
    nested canvas pixels, pointer capture and close-policy regressions. The
    control fixture also passes through the normal desktop GDB path
  - Linux OpenMotif backend: 25/25 headless tests plus the CDE desktop
    control fixture, including native picker fields and centered panels
  - Linux OPEN LOOK/XView backend in Docker with Xephyr and olwm: SDK 1.4.0
    passed 34/39 tests in the November 24 run; the November 28 focused run
    resolves text resizing. Tab-height and other exit-allocation issues remain
  - Linux Window Maker/WINGs backend in Docker with Xephyr and Window Maker;
    classic input/picker/panel checks pass on the desktop, while full CTest
    reports 20/22 due to Fontconfig/Pango exit allocations
  - Linux GEMix backend through Docker and local rasta, both direct AES/VDI
    and serialized libgem/gemd builds (20/21 and 21/22; existing SDK menu
    restoration failure). SDK extended selectors, standard alerts and packet-driven input are used;
    direct-backend regressions also
    cover nested tab/split/canvas framebuffer composition and secondary
    canvas button identity. On 2026-10-21, full Rasta desktop colors and
    viewer-driven GDB/MI shutdown pass with 32-bit output and inversion off;
    the 2026-10-22 full suites pass 20/21 direct and 21/22 proxy tests,
    with the remaining final menu-strip restoration assertion failure
  - Windows backend (Docker MinGW build, run natively in the Windows 11 VM)
  - Haiku backend (Docker cross-build, deploy and run over SSH)
  - macOS AppKit backend (AppleClang 17 on VM `mike`, 19/19 CTests in the
    2026-10-21 Debug run; interactive LLDB stops and session shutdown verified)

The suite counts above describe dated runs, not an automatically updated
qualification of every later revision. Runtime-tested does not imply an exhaustive interactive walkthrough. The
[feature matrix](book-of-native/FEATURE-MATRIX.md) records per-feature
coverage; the [macOS runtime note](../notes/MACOS-REMOTE-RUNTIME.md) separates
automated regressions and targeted visual checks from the still-incomplete
full-gallery walkthrough.

The portable full-monitor CRT shader demo is available as `vision --retro-terminal`.
Its selected upstream effects, shell and rendering tests, and current backend
limits are recorded in the [feature matrix](book-of-native/FEATURE-MATRIX.md).

## Chapters

1. [Getting started](book-of-native/GETTING-STARTED.md)
   Build the project, run Vision, and understand the output layout.

2. [Build system](book-of-native/BUILD-SYSTEM.md)
   How top-level CMake and Docker-backed backend targets are organized.

3. [Patterns: source layering and native bindings](book-of-native/PATTERNS-LAYERING.md)
   Public API boundaries, the three implementation layers, and native
   handle/object mappings. Expands Architecture Sections 1 and 2.

4. [Patterns: geometry and type conventions](book-of-native/PATTERNS-GEOMETRY.md)
   Shared value types used by geometry, windows, graphics, and events.

5. [Patterns: signal and event dispatching](book-of-native/PATTERNS-SIGNALS.md)
   Public event contracts, connection lifetimes, and synchronous dispatch.
   Expands Architecture Section 3.

6. [Patterns: cached properties](book-of-native/PATTERNS-PROPERTIES.md)
   Setter/getter naming, portable caches, and native-originated updates.
   Expands Architecture Section 4.

7. [Patterns: windows and app windows](book-of-native/PATTERNS-WINDOWS.md)
   Window state, hierarchy, lifecycle, layout, and backend obligations.
   Expands Architecture Section 5.

8. [Patterns: window painting](book-of-native/PATTERNS-PAINTING.md)
   Graphics contexts, paint-event lifetimes, clipping, and invalidation.
   Expands Architecture Section 6.

9. [Patterns: custom and themed drawing](book-of-native/PATTERNS-THEME.md)
   Native theme primitives, semantic control states, and portable fallbacks.
   Expands Architecture Section 7.

10. [Drawing primitives](book-of-native/DRAWING-PRIMITIVES.md)
    Application reference for window and image graphics, PNG/JPEG I/O, text
    measurement, and themed control drawing.

11. [Patterns: application entry and main loop](book-of-native/PATTERNS-APPLICATION.md)
    Portable startup through `program()`, `app::run()`, and backend launchers.
    Expands Architecture Section 8.

12. [Patterns: screens and virtual desktops](book-of-native/PATTERNS-SCREENS.md)
    Snapshot lifetime, work areas, primary selection, and backend detection.
    Expands Architecture Section 9.

13. [Patterns: stock and portable fonts](book-of-native/PATTERNS-FONTS.md)
    Byte ownership, private registrations, measurement and rasterization.
    Expands Architecture Section 10.

14. [Patterns: clipboard and text editing](book-of-native/PATTERNS-CLIPBOARD-TEXT-EDITING.md)
    Typed clipboard transactions, editor modes, live complete-value
    validation, selection, and direct or keyboard clipboard commands.
    Expands Architecture Sections 11 and 12.

15. [Patterns: advanced table views](book-of-native/PATTERNS-TABLE-VIEW.md)
    Model ownership, stable row identity, virtualization, grouping, search,
    and backend adaptation. Expands Architecture Section 13.

16. [Patterns: source editing](book-of-native/PATTERNS-CODE-EDIT.md)
    Canonical source storage, overlays, lexers, completion, shared painting,
    and backend input translation. Expands Architecture Section 14.

17. [Patterns: classic tree views](book-of-native/PATTERNS-TREE-VIEW.md)
    Owned hierarchy, stable IDs, visibility, disclosure and native adapters.
    Expands Architecture Section 15.

18. [Patterns: split views and tabs](book-of-native/PATTERNS-SPLIT-VIEWS-AND-TABS.md)
    Split/tab layout ownership, native content transitions, floating shells,
    interaction, themed painting, and persistence. Expands Architecture
    Section 16.

19. [Patterns: input, standard dialogs, and window chrome](book-of-native/PATTERNS-INPUT-DIALOGS-WINDOW-CHROME.md)
    File icons, special directories, combo and list boxes, directory and
    message dialogs, non-client rulers, status bars, native adaptation, and
    extensibility. Expands Architecture Section 17.

20. [Patterns: structural panels and paintable canvases](book-of-native/PATTERNS-PANELS-AND-CANVASES.md)
    Container and drawing-surface roles, explicit child lifecycle, chrome
    versus client geometry, 32-bit content bounds, scrollbar resolution,
    and painting order. Expands Architecture Sections 18 and 19.

21. [Feature matrix](book-of-native/FEATURE-MATRIX.md)
    Per-backend feature and test status for what is implemented now.

22. [Background delivery, PCM output, and child ownership](book-of-native/PATTERNS-BACKGROUND-SERVICES.md)
    Scoped C++20 UI results, bounded PCM peers and shell-free child ownership.
    Expands Architecture Section 20.

23. [Portable programmable image shaders](book-of-native/PATTERNS-IMAGE-SHADERS.md)
    Bounded CPU image programs, canvas composition, temporal history and
    coalesced generation-safe scheduling. Expands Architecture Section 21.

24. [Resource packs](book-of-native/RESOURCES.md)
    Typed assets, backend profiles, fallback ranking, JSON manifests, binary
    file/memory round trips and C++ embedding. Expands Architecture Section 17.

25. [Persistent configuration](book-of-native/CONFIGURATION.md)
    Typed settings bindings, timeout caches, native per-user stores and
    safe file publication. Expands Architecture Sections 8 and 17.

For a tutorial organized around complete programs, see
[Programming Native](PROGRAMMING-NATIVE.md).


## Earlier verification records

Linux GLSL context coexistence is fixed in the EGL adapter: it preserves and
restores the surrounding EGL/GLX toolkit context, including accelerated SDL
renderers. Context failures now include the operation and EGL error code.
The original GLSL pipeline was verified on an Intel Iris Xe desktop. The
2026-10-14 macOS Debug audit on `leia` passes four focused tests, including
real CGL context preservation, and the original GLSL terminal smoke. It does
not establish visual acceptance or frame-rate guarantees. The earlier Windows
VM suite passed 16 tests with two desktop-OpenGL skips. That Haiku run passed 18
regression executables with Mesa softpipe, including real GLSL rendering and
context ownership, as well as the portable CPU profile. The feature matrix
records the exact scope of these target runs.


The 2026-10-15 review, completed non-Amiga adjustments, dated verification
and narrow SDK sanitizer exceptions are in [ADJUST.md](../ADJUST.md).
Passing regressions do not establish exhaustive standards conformance.
`docker-amiga-check` qualifies runtime prerequisites only and currently fails;
AmigaOS is not an implemented backend.

GEM physical input is available with the optional `gem/input.h` extension
and matching GEM libraries/server; the published AES-only SDK remains
unsupported for held keys. The C++ API and standard AES fallback are
unchanged. See [CPC acceptance](../notes/CPC-UAT.md) for validation and limitations.
