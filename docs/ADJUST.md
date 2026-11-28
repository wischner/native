# Standards review and repair record — 2026-10-15

Reviewed 2026-10-15 against `docs/standards/ARCHITECTURE.md`,
`docs/standards/CPP-CODING-STYLE.md` and `AGENTS.md`. This records that repair
pass, including its shader corrections. It is historical evidence, not an active worklist or a claim that later revisions
have passed the same checks.

The requested AmigaOS library is **not implemented**. A reproducible runtime
qualification target exists, but the available compiler/runtime fails its
prerequisites. Do not count that target as a backend, a library build or a
successful port. A00 records the blocking evidence and the implementation gate.

## Repair pass (2026-10-15)

The user excluded A00 (Amiga) from this pass. A01–A18 are repaired as described
below. Completed work orders are retained in Git history; this disposition
and verification record preserve their evidence. No Amiga files or
qualification behavior were changed by that pass.

| ID | Implemented adjustment | Maintained verification |
| --- | --- | --- |
| A01 | Private object/resource-generation guards stop callback continuations after deletion or recreation; graphics restoration observes drawer lifetime; modal completion follows peer release; signals retain callable/state during mutation and owner deletion | Lifecycle, core signal, native control/input and close tests |
| A02 | Reference-counted display leases distinguish initialized external displays from Native-owned displays; only the final owned lease terminates EGL | Deterministic EGL/GLX fixture, simultaneous real renderers and live replacement |
| A03 | OPEN LOOK locks pipe publication/write/close, validates nonblocking/CLOEXEC setup and clears the wake callback before close | Shared concurrent-delivery tests and OPEN LOOK runtime suite; no Haiku/Linux thread-sanitizer claim |
| A04 | Haiku serializes startup, application messages and window callbacks through one recursive UI gate, always acquired before native looper locks; native retirement is asynchronous; Quit releases the gate before BeAPI thread exit; adopted button state publishes its completed native view before attachment | Native two-window paint/resize/update stress, lifecycle and close tests; no target race-detector claim |
| A05 | Rectangle endpoints return int32; line differences/products use int64; containment/intersection widen before arithmetic | Boundary geometry plus nested window/input suites |
| A06 | Live GLSL installation commits the prepared renderer, output and history together; failed replacement preserves the previous installation | Real renderer/live installation test |
| A07 | All history edges exist before any pass samples them; reset/resize targets are staged; failed ticks preserve committed history | Real later-pass history pixels, reset, resize and failed later-pass retry |
| A08 | Source/viewport/asset/derived extents obey 4096 and device limits; conservative 256 MiB admission counts retained and candidate pixels, readback and staging; uploaded assets have no duplicate renderer CPU copy | Real renderer extent and oversized graph tests; package bounds tests |
| A09 | Vision retires stopped workers to an independent join controller; captured services remain owned through completion | Blocked-worker retirement regression and process/audio/service suites |
| A10 | Font roots and registry discovery live in platform adapters; traversal and inspection remain standard C++ in core | Font enumeration tests and final native Windows registry/font assertions pass |
| A11 | Motif list content/combo widgets and macOS delegates use their owning peers; callback-facing reverse lookups remain | Native Motif/macOS runtime, recreation and teardown tests |
| A12 | Collapsing an unselected tree preserves no selection; replacement expands ancestors of a preserved selected ID | Window API tree regression and collection suites |
| A13 | XView menu/combo items have explicit release ownership; independently reproduced SDK allocations have narrow documented exceptions | Toolkit-only controls and leak-enabled affected runtime tests; policy below |
| A14 | Optional Fontconfig C API replaces fc-match shell execution; SDL2_ttf and bitmap fallback remain optional | Normal SDL2 suite and Docker bitmap-only build with three focused runtime tests |
| A15 | Required file headers restored; shortcut/parser and GL loader bodies moved to cpp; renderer expanded into readable functions with private snake_case entry names | Warning-clean backend rebuilds, header/tab/dense-code scan |
| A16 | Both manuals, standards, matrix, dependency lists and remote notes describe implemented behavior and measured evidence; missing font/tree chapters supplied | Markdown link audit and documented test inventory |
| A17 | Native close requests on all existing backends route through request_close; explicit destruction still forces teardown | Real native cancellation then acceptance on each backend |
| A18 | Peer, lifetime and input allocation belong to the creation rollback transaction; partial native acquisition is unwound and retry remains possible | Fault-injected allocations, throwing hooks, retry and callback teardown regression |

`rect::x2()`/`y2()` intentionally widen their public return type to
`std::int32_t`; rebuild consumers and update exact-return-type declarations.
Public window/graphics private layout also changed; rebuild all consumers.
No OS or toolkit types were added to the public interface.

## Scope and verification

The original inventory covered 605 first-party C++/Objective-C++ files and
119,439 lines. After repairs it covers 628 files and 121,874 lines, plus 62
maintained Markdown documents. Vendor code and attributed assets retain their
provenance exemptions. The mechanical scan finds no missing required file
headers, tabs, dense multi-statement files or broken maintained Markdown file
links. It does not prove every execution path correct. Approximately 50 files
still exceed the advisory 500-line size; splitting them without a demonstrated
responsibility boundary was not justified. A theme-interface split remains
deferred until a concrete responsibility boundary and maintenance cost justify
changing every backend.

All nine existing Docker-backed backend targets build. The configured remote
AppleClang/macOS build is the explicit documented SDK exception. Current tests:

| Build selection | Final verification |
| --- | --- |
| SDL2 | 24/24 pass; bitmap-only build also passes 3/3 focused tests |
| X11/Athena | 19/19 pass under Docker/Xvfb |
| OpenMotif | 22/22 pass under Docker/Xvfb, with narrow SDK exceptions below |
| OPEN LOOK | 22/22 pass under Docker/Xvfb, with narrow SDK exception below |
| Window Maker | 18/18 pass under Docker/Xvfb, with narrow SDK exception below |
| GEMix direct | 18/18 pass |
| GEMix/gemd | 18/18 pass; private renderer fixture runs directly without an unnecessary server |
| macOS | 17/17 pass on leia, including real CGL and GLSL history execution |
| Windows | Final native VM run: 16 pass, 2 OpenGL skips; all deployed binary hashes match Docker artifacts |
| Haiku | 18/18 regression executables pass with Mesa softpipe, including real GLSL rendering/context ownership; original-GLSL terminal smoke passes |
| AmigaOS qualification | Excluded from this repair pass; A00 remains open |

Logs are local `build/adjust-*-build.log`, `build/adjust-*-ctest.log` and
platform-specific runtime logs. Final VM evidence is
`build/adjust-windows-final-report.json`, `build/adjust-haiku-runtime.log` and
`build/adjust-haiku-final-hashes.log`. The user approved both deployments; no
deployment approval remains pending. The temporary Windows test task was removed,
preserving the maintained debugger task. Independent reproductions remain scratch
artifacts; maintained regressions are registered in tests/CMakeLists.txt and
the book's build-system test tables. Cross-built test fixtures accept explicit
`--data`/asset paths rather than assuming Linux source paths on a target OS.

### Sanitizer policy and remaining acceptance limits

The repaired XView menu-item leak is not suppressed. SDK-only executables link
no Native code and independently reproduce Motif's two 104-byte selection
records (`XtOwnSelection`/`XtDisownSelection`) and 16-byte notebook navigator
(`_XmSFAddNavigator`), XView's 16-byte PANEL_TEXT drop-interest node
(`win_add_drop_interest`), and WINGs' font-pattern retention (`WMCreateFont`,
6,633 bytes in 134 allocations in the minimal run). Only those SDK paths are
excepted in the affected tests. Their library-owned allocations remain checked.

The Linux EGL/GLX loader keeps vendor dispatch/TLS metadata resident using
RTLD_NODELETE where supported, while releasing actual context/surface/display
leases. Hosted GNU Debug real-renderer tests keep Mesa's software-driver code
mapped with ASan first in LD_PRELOAD; this preserves SDK metadata roots and
symbols across unload rather than suppressing Native leaks. The test uses no
leak suppression or detect_leaks=0. Existing test-specific historical sanitizer
settings elsewhere are unchanged: not every registered test performs leak
checking. Do not describe these results as proof that the upstream SDKs leak
nothing.

Windows desktop OpenGL availability and Haiku's optional Mesa runtime/driver
selection are separate from CPU profile correctness. Full-gallery visual approval, real-device sound and
non-SDL held-key/capture parity remain limited to the evidence in the matrix;
this repair pass does not invent new acceptance. No whole-library race-detector
or exhaustive-path certification is claimed.

## Haiku GLSL implementation follow-up (2026-10-15)

The earlier Haiku factory stub is replaced by a private OSMesa adapter. Core
OpenGL 3.3 is checked at runtime; missing library/entry points and insufficient
versions retain the diagnostic/fallback contract. No public API or native
control kind changes. A thread-local weak activation marker and peer-owned
predecessor states preserve binding order and retire nested peers safely.
Foreign Mesa contexts are rejected before their dispatch changes; this avoids
interpreting another native GL client's private state as an OSMesa context.
The lazily loaded Mesa driver stays resident until process shutdown while
per-peer GL resources/context release normally.

The VM already contains libOSMesa.so.8. Mesa 22.0.5 llvmpipe faults inside its
vertex JIT during the first draw. This is a reproduced runtime fault, separately
from the now-implemented adapter. Native rejects that known unsafe combination
before drawing and names GALLIUM_DRIVER=softpipe. Softpipe is selected by the
launching process, Haiku F5 profile and GLSL CTests; Native never mutates the
process environment. No package installation or global VM change was needed.

All 18 regression executables pass without skips under softpipe, including
native_haiku_glsl_context_tests and the real GLSL pixel/history/replacement
regression. The original eleven-pass GLSL CRT terminal smoke exits zero after
active shader output and successful shell capture. The visible demo also ran
and the user confirmed it works. This is software rendering, not a GPU
performance or exact upstream pixel-parity claim. Current local evidence is
`build/haiku-glsl-build.log`, `build/haiku-glsl-runtime.log`,
`build/haiku-glsl-terminal-smoke.log` and
`build/haiku-glsl-final-verification.log`. All 19 deployed binary hashes
(Vision plus the 18 tests) match the final Docker artifacts.
Original pre-port Haiku skip results above/elsewhere are historical and are
superseded for this supported runtime configuration.

## A00 — Amiga runtime qualification remains blocked

AmigaOS 3.1/m68k has no Native library backend or Vision binary. The pinned
qualification image is
`wischner/gcc-m68k-amiga@sha256:7622740b8aaa5c1a5444ec3ccf04e9506f71375300b0946e1382d67c56692cff`.
Its GCC 16.1.1b uses `--enable-threads=no`; linking pthread does not supply
missing C++ mutex, jthread or stop-aware condition-variable classes.

Filesystem probes also fail: newlib leaves `stat` and `_link` unresolved;
libnix reaches `__xpg_strerror_r`; clib2 exposes `statvfs` and `strtold`;
the ixemul probe cannot read the bundled `errno.h` under the host UID.
These are measured results for this image, not every Amiga toolchain.

```bash
cmake -S . -B build/cmake
cmake --build build/cmake --target docker-amiga-check
```

The diagnostic attempts both checks and records `threads.log` and
`filesystem.log` under `build/amiga-toolchain/`. The same probe sources compile,
link and run in the hosted SDL2 SDK. Before a backend can be introduced, a
matching C++ runtime must pass real threading/cancellation and standard
filesystem/stream tests on the destination, including Amiga volume names and
assigns. No-op threading, substitutions in `namespace std` or replacing the
shared filesystem contract with direct DOS calls would satisfy that gate.

A successful toolchain probe would still not qualify native UI, device or
emulator behavior. The normal layering, Docker, documentation and UAT rules
apply to any eventual backend. No launch profile should point to a nonexistent
program. See the [build chapter](manuals/book-of-native/BUILD-SYSTEM.md#amiga-runtime-qualification)
for the maintained qualification target.
