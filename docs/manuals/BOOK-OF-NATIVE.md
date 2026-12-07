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

Native has eleven backend selections: eight Linux toolkits (GTK Wayland,
elementary/Granite, X11/Athena, SDL2, Motif/CDE, OPEN LOOK, Window Maker and
GEMix), plus Windows, Haiku and macOS. GEMix has direct and gemd transports,
so development uses eleven Docker build targets plus the remote Mac build.
Amiga is a failing toolchain qualification target, not an implemented backend.

The public API includes windows, menus, text editing, classic and virtual
collections, standard dialogs, settings and pickers, docking layouts, drawing,
resources, persistent configuration and background services. Platform handles
remain private to adapters and peers. Native controls retain their toolkit's
painting and input where their semantics match; the
[native/custom audit](../notes/CUSTOM.md) explains shared and composed controls.

Table columns support resizing, reordering and sort requests. Applications
own the model's sort order; Vision demonstrates it for materialized and virtual
rows. File dialogs accept separate patterns or semicolon alternatives such as
`*.txt;*.md`, using native type choices or a combined mask. See the
[table chapter](book-of-native/PATTERNS-TABLE-VIEW.md) and
[dialog lifecycle](book-of-native/PATTERNS-WINDOWS.md#file-open-and-save-dialogs).

| Runtime | Maintained development path |
| --- | --- |
| GTK Wayland | Docker SDK, host Wayland or headless Weston |
| elementary OS | Separate Docker build, deployment to `echo`'s Pantheon desktop |
| X11/Athena | Docker SDK, monochrome Xephyr/TWM |
| SDL2 | Docker SDK, SDL desktop; dummy driver for applicable tests |
| Motif/CDE, OPEN LOOK, Window Maker | Separate Docker SDKs and matching nested desktops |
| GEM direct and gemd | Published SDK, Rasta; gemd/viewer/GDB F5 session |
| Windows | Docker MinGW/WinUI SDK, native VM `whiskey` |
| Haiku | Docker cross-toolchain, native VM `hotel` |
| macOS | Remote AppleClang/Apple SDK build on `mike` |

The [feature matrix](book-of-native/FEATURE-MATRIX.md) is the dated verification
record; its suite counts apply to the tested revisions, not every later build.
The [backend issue register](../notes/BACKEND-OPEN-ISSUES.md) tracks unresolved
diagnostics and capability limits. The December 3
[whole-library audit](book-of-native/FEATURE-MATRIX.md#whole-library-uat-catalogue-and-parity-audit-2026-12-03)
and its December 4 follow-up record successful builds on every target and
passing automated suites. The OPEN LOOK window Quit defect reproduced there
has a [December 7 fix](../uat/runs/2026-12-07-pickers-close.md), with ordinary
passing Settings and picker regressions; user desktop acceptance remains
pending. Historical failures need their own reruns before they are treated
as fixed.

The December 7 [OPEN LOOK SDK refresh](book-of-native/FEATURE-MATRIX.md#open-look-aligned-command-captions-2026-12-07)
uses SDK 1.7.0's aligned-button renderer. Caption pixel checks and all 52 CTest
cases have passing results under the documented runtime/allocation settings;
the dated record distinguishes unsuppressed exit leaks from behavior checks.

[UAT](../uat/README.md) is a separate manual acceptance phase. Table/header
retests and file-dialog visual checks remain pending where recorded; compiling
or invoking a native callback does not close them. The catalogue covers the
whole public library on every backend; each scenario names its Vision entry
point, including `vision --uat-workbench` for features without another window.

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


## Verification references

Use the [feature matrix](book-of-native/FEATURE-MATRIX.md),
[UAT reports](../uat/README.md) and matching
[remote runtime notes](../notes/README.md) for test evidence. The
[2026-10-15 standards review](../ADJUST.md) retains the completed repair
summary, narrow SDK sanitizer exceptions and unresolved Amiga prerequisites.
It is historical evidence, not a current full-suite certification.
