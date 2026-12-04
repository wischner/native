# Backend open issues

Reviewed against the maintained code and recorded results on 2026-12-04.
This register tracks unresolved diagnostics, capability limits and acceptance
gaps. It does not treat an old failure as fixed without later evidence, or an
old successful suite as certification of the current revision. Dated runs
belong in the [feature matrix](../manuals/book-of-native/FEATURE-MATRIX.md),
[standards review](../ADJUST.md) and [UAT reports](../uat/README.md).

## Current open issues

| Area | Remaining issue or qualification limit | Evidence / next acceptance |
| --- | --- | --- |
| Tables and headers | Mac group spacing, resize/reorder separation and cursor restoration, and Haiku resize flicker have revised fixes awaiting visual retest. Other first-pass table reports also remain awaiting UAT. | [UAT issue register](../uat/ISSUES.md) and [second retest](../uat/runs/2026-11-28-retest.md) |
| File dialogs | Compound-filter fixes build on all targets. Physical chooser input, theme/scaling, multiple-selection and overwrite choices remain unqualified where the audit says NOT RUN. | [File-dialog audit](../uat/runs/2026-11-28-file-dialogs.md) |
| Motif/CDE | Native file-dialog assertions pass, but exit reports an unsuppressed 104-byte Xt color-selection allocation. The native-only baseline does not reproduce it, so it is not a proven SDK exception. | [File-dialog audit](../uat/runs/2026-11-28-file-dialogs.md) |
| Motif/CDE controls | Broader native/classic control runs have reported IconGadget/tree graphics-context retention after functional checks pass; bare Xvfb and CDE have different outcomes. | [Table implementation checks](../uat/runs/2026-11-28-implementation.md) and dated matrix runs |
| OPEN LOOK shutdown | Older split/menu/owned-teardown runs report XView allocations. Native scrollbar-click then teardown needs its own physical retest; synthesized scrollbar requests do not qualify it. | [SDK run](#open-look-sdk-140-validation-2026-11-24) and table UAT |
| OPEN LOOK window Quit | olwm **Quit** can leave an empty frame on screen with every control removed. It was reported on the collection window and reproduced on Settings and Pickers: click the empty part of the navigator list, then the page. It is deliberately left unfixed for now. Separately, terminating Vision with SIGTERM faults inside XView's process-death teardown of a main-window panel list (`panel_list_destroy`). | [COL-001](../uat/ISSUES.md), [2026-12-04 report](../uat/runs/2026-12-04-reported.md); `native_openlook_settings_quit_tests` (expected failure) reproduces it |
| Window Maker shutdown | Broader repaint/classic fixtures have reported Fontconfig/Pango retention. The current focused native file-dialog suite passes with the existing narrow exceptions; that does not requalify every historical allocation path. | [Field review](../manuals/book-of-native/FEATURE-MATRIX.md#open-look-wings-and-cde-field-follow-up-2026-10-23) and file audit |
| AppKit | The complete remote CTest suite passes, including the date/time picker presentation checks and the three-button alert answered with real clicks (the reported freeze, CHROME-001, is fixed and awaits UAT). The full gallery walkthrough remains a manual UAT task. | [Parity audit](../manuals/book-of-native/FEATURE-MATRIX.md#whole-library-uat-catalogue-and-parity-audit-2026-12-03), [Mac runtime](MACOS-REMOTE-RUNTIME.md) |
| Windows debugging | Running-target Pause/Stop can hang waiting for GDBserver's remote interrupt. Closing Vision ends the session normally. | [Windows runtime](WINDOWS-VM-RUNTIME.md) |
| elementary desktop | Recorded GTK/compositor startup and resize timeouts passed focused reruns after recovery; headless Weston is not Pantheon acceptance. Physical input, accessibility, cross-application clipboard and file-portal behavior need destination checks. | [elementary runtime](ELEMENTARY-VM-RUNTIME.md) |
| Amiga | C++ threading and filesystem qualification fail; no UI backend exists. | [A00](../ADJUST.md#a00--amiga-runtime-qualification-remains-blocked) |

Do not broaden sanitizer suppressions to close these entries. The independently
reproduced SDK exceptions and their scope are recorded in
[the standards review](../ADJUST.md#sanitizer-policy-and-remaining-acceptance-limits).
A functional pass and a clean sanitizer exit are separate results.

## Capability and runtime limits

- **File selection:** all maintained backends implement open, save and folder
  dialogs. Windows, GTK/elementary and Mac offer named file-type choices;
  one-mask selectors combine groups. Windows, GTK/elementary, Mac, Haiku,
  SDL2 and Motif return every selected file. Athena, OPEN LOOK, WINGs and GEM
  return one path even when multiple selection is requested, because their
  standard selectors are single-selection widgets. See
  [the dialog contract](../manuals/programming-native/09-OWNED-WINDOWS-AND-DIALOGS.md).
- **Standard command icons:** GEM supplies Ted's eight command masks; GTK
  Wayland/elementary, macOS and Windows supply all twelve commands from their
  icon theme, SF Symbols or WinUI glyph font. X11, SDL2, Motif, OPEN LOOK,
  Window Maker and Haiku have no desktop catalog and return null, so
  applications provide fallbacks.
- **Pointer input:** SDL2 offers relative capture; X11-family backends and
  Windows offer drag capture at any time. GTK Wayland/elementary, macOS and
  Haiku grant drag capture only while a button is held, using their native
  press grabs. GEM rejects explicit capture because AES exposes no
  application pointer lease. Private control gestures are independent of this capability. No
  backend promises raw/unaccelerated motion. Physical hiding/restoration and
  capture acceptance are separate from callback tests.
- **Wayland:** top-level placement is compositor-owned and monitor geometry
  is used as work area. Native GTK/Granite snapshots represent steady states,
  not every intermediate animation or physical HiDPI configuration. Stock
  GtkSourceView editing and shared custom-editor modes have separate paths.
- **GEM input:** the published SDK includes `gem/input.h` and matching
  libraries/gemd for physical press/release/reset packets. Older AES-only SDKs
  lack that capability. Text input remains ASCII-only; viewer focus/wheel
  behavior must be qualified with the actual runtime. See [CPC acceptance](CPC-UAT.md).
- **Image shaders:** the portable profile is CPU execution; optional GLSL uses
  private OpenGL adapters on Linux, Windows, Mac and Haiku. UI-thread execution
  and readback can delay input. Real-device performance and original CRT visual
  acceptance are not established by pixel/lifetime/smoke tests.
- **Windows GLSL:** the configured VM's desktop OpenGL is unavailable in the
  recorded runs; renderer tests skip rather than claim execution.
- **Haiku GLSL:** optional Mesa OSMesa is verified with Mesa 22.0.5 and
  `GALLIUM_DRIVER=softpipe`. Its llvmpipe JIT is rejected before drawing. Foreign
  Mesa bindings must be released before Native activation. See
  [Haiku runtime](HAIKU-REMOTE-RUNTIME.md).
- **Audio and held keys:** muted/dummy PCM checks do not prove audible output,
  and synthesized input does not prove device/focus behavior. Use the
  [services acceptance window](../manuals/programming-native/19-BACKGROUND-WORK-AND-SERVICES.md)
  on each destination.

## OPEN LOOK SDK 1.4.0 validation (2026-11-24)

The recorded upgrade run passed 34/39 CTests. Its text-field resize crash,
tab-height reset assertion and split/menu/owned-teardown exit allocations also
reproduced with the same binaries against SDK 1.3.1. The text-scroll repair
below subsequently passes the full native control runtime. The other failures
are not closed by that focused rerun. Native item teardown also has separate
table close/reopen evidence in the UAT reports.

The current build, F5 and standalone paths use `native-openlook-sdk:2`, based
on SDK 1.4.0 / OpenLook v0.5.0 with repository patches. See
[the dated matrix run](../manuals/book-of-native/FEATURE-MATRIX.md#open-look-sdk-140-upgrade-2026-11-24)
for the original comparison and sanitizer settings.

## GEM colour presenter limits (2026-11-17)

The hosted presenter permits eight simultaneous layers, at most 8 MiB per
layer and a 16-bit byte pitch. Native reports allocation/upload failure rather
than silently dithering. Colour layers publish independently of raw VDI
update batching and do not promise preservation of intermediate monochrome
snapshots under a caller's private `wind_update` lock. Ordinary monochrome
windows retain their VDI path. These handles and locks are not public Native
API. See [GEM composition](../manuals/book-of-native/PATTERNS-PAINTING.md#gem-colour-composition).

## Resolved issues retained for linked evidence

### SDL tab-height reset regression (2026-11-17)

Resolved 2026-12-03. `native_window_api_tests` reported “clearing the
override restores themed tab geometry” on SDL2, X11, Motif and OPEN LOOK.
Clearing the override before creation restored a stale constructor height,
and the backend layout hook did not record the themed height. `tab_view` now
keeps the themed height separately from the override; the full SDL2, X11,
Motif and OPEN LOOK suites pass. See the
[parity audit](../manuals/book-of-native/FEATURE-MATRIX.md#whole-library-uat-catalogue-and-parity-audit-2026-12-03).

### OPEN LOOK text-field resize (2026-11-17)

Resolved 2026-11-28 by `scripts/linux/openlook/text-scroll-bounds.patch` in the
shared SDK build. Shrinking a native field formerly faulted in XView's
`update_value_offset`, including with the original adapter. The patch bounds
string traversal and font measurement. Both the SDK-only narrow-field
regression and full `native_openlook_runtime_tests` pass; see the
[file-dialog audit](../uat/runs/2026-11-28-file-dialogs.md).

### GEM compact frame gutter (2026-11-10)

Resolved by GEM SDK 1.5.2, revision
`89fdb8b83d7fb61395a3779b9b5690b1c88ecce3`. A one-pixel compact frame replaces
the four-pixel gutter and extra corner strokes, so status strips meet the
bottom border. Native accepts both old and corrected geometry; AES still owns
frame painting and resize input. Both transports passed the focused checks.
The published 1.5.2 image was recorded at manifest digest
`sha256:436bcf41e27fb0f0d23a6f7546e0be3258dfc599e4e3e67f596f6a4958a9e67d`.
The old menu-strip assertion was also superseded by native reserved-strip
semantics in the later [cross-backend audit](../manuals/book-of-native/FEATURE-MATRIX.md#cross-backend-feature-audit-2026-11-06).

## Deferred maintenance

The broad `theme` interface remains shared by its consumers. A split into
narrower interfaces was reviewed and deferred: file size or getter count alone
does not justify changing every backend. Revisit only with a demonstrated
responsibility boundary and maintenance benefit. The current implementation
is documented in [the theme chapter](../manuals/book-of-native/PATTERNS-THEME.md).
