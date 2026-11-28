# File-dialog audit — 2026-11-28

Scope: open files, save files, folder selection, compound masks and native
presentation. Reproduction: `vision --uat-files <fixture-directory>`;
[acceptance scenarios](../FILE-DIALOGS.md) use stable UAT-FILE identifiers.

## Implementation coverage

All maintained backends implement all three dialog modes. `file_filter`
accepts separate patterns and semicolon alternatives such as `*.txt;*.md`.
Setters trim surrounding whitespace, discard duplicate/empty alternatives,
and canonicalize an empty group or `*.*` to `*`, including extensionless names.
Directories remain navigable independently of filename masks.

| Backend | Open / save / folder | Multiple patterns and groups | Presentation |
| --- | --- | --- | --- |
| Windows | Implemented | Common Item Dialog named type choices; semicolon alternatives | Native shell panels |
| macOS | Implemented | Native File type popup; extension UTTypes plus filename-wildcard delegate; All files clears restrictions | Native AppKit sheets and accessory controls |
| GTK4 Wayland | Implemented | GtkFileDialog named choices; multiple patterns per GtkFileFilter | Native GTK/desktop chooser |
| elementary OS | Implemented | Same GTK adapter and filter semantics | Native elementary desktop chooser |
| Haiku | Implemented | BRefFilter combines all groups | Native BFilePanel |
| Motif/CDE | Implemented | Native editable mask combines all groups; custom search populates the standard file list | Native FileSelectionBox |
| OPEN LOOK | Implemented | Native filter callback combines all groups; open disables nonmatches, save omits them | Native File_chooser |
| Window Maker | Implemented | All groups passed to repaired WINGs fileTypes matching, in both open and save | Native WINGs panels |
| X11/Athena | Implemented | All groups combined by the shared wildcard matcher | Athena widgets |
| SDL2 | Implemented | All groups combined by the shared wildcard matcher | Existing themed filesystem browser |
| GEM, direct and gemd | Implemented | All groups combined into the SDK's editable semicolon mask | Native AES selectors |

On a one-mask backend an All files group intentionally makes the combined
mask unrestricted. Windows, GTK, Mac and Haiku support multiple file selection;
Athena and the classic selectors/SDL browser currently return one path.
This does not affect support for multiple filename patterns.

## Defects corrected

- Compound strings were passed as a single literal pattern by most backends.
  Shared setter normalization now makes them equivalent to separate entries.
- Motif ignored configured patterns and started at `*`. Its native file list
  now evaluates the full mask; initial paths identifying files use their parent.
- WINGs accepted a fileTypes argument but never used it during directory
  enumeration. The SDK patch matches alternative masks for open and save,
  refreshes its cached root column, and preserves folder navigation. The Native
  adapter now passes every configured pattern instead of null.
- GEM discarded every group after the first; both transports now receive all.
- AppKit previously merged all groups, so an All files group overrode every
  restrictive group. A native popup switches groups, and a delegate supports
  filename wildcards that cannot be represented by extensions alone.
- Windows/GTK/Mac folder panels now ignore inherited filename filters.
- Mac, Haiku, WINGs and XView now confirm an existing destination when appending
  the default extension changes the path already checked by the native panel.
- XView native text scrolling could read outside a string while a file chooser
  narrowed its fields. The SDK patch bounds character traversal and uses Xlib
  font measurement for bytes outside a font's character range. Its standalone
  narrow-field regression preserves text through shrinking and growing.

## Verification and limits

Build logs: `build/file-dialog-<backend>-build.log`. Runtime logs use
`build/file-dialog-<backend>-tests.log` (the final Motif run uses
`build/file-dialog-motif-final-tests.log`). The final focused results are:

| Backend / check | Result |
| --- | --- |
| All eleven Docker targets, including both GEM transports | Build PASS |
| Remote Mac `mike`, AppleClang / Apple SDK | Build PASS |
| X11, SDL2, GTK Wayland, elementary | Core + filter API: 2/2 PASS on each |
| Window Maker native desktop | Core, filter API, native open/save/folder lists and cancellation: 3/3 PASS |
| OPEN LOOK native desktop | Core, filter API, native dialogs, full control runtime and SDK narrow-field regression: 5/5 PASS |
| GEM direct and gemd | Core, filter API and native input (open/save/folder acceptance): 3/3 PASS on each |
| Mac native desktop | Core, filter API and configured AppKit panels/type switching: 3/3 PASS |
| Windows VM `whiskey` | Core + filter API executables: PASS |
| Haiku VM `hotel` | Core + filter API executables: PASS |
| Motif/CDE native desktop | Core + filter API: PASS; native dialog assertions PASS, but CTest FAILS at exit on the allocation below |
| Documentation | Local links/headings and all fourteen UAT IDs: PASS |

Motif's focused native test reports a 104-byte allocation from
`XtGetSelectionValue` through `_XmColorObjCreate` after its dialog assertions
pass. The native-only allocation scenario 0 passes, so this audit does not
classify that report as a proven SDK-only exception or add a suppression.
It remains an unresolved sanitizer diagnostic. Core/filter API checks alone
on Windows, Haiku, GTK, SDL2 and Athena do not qualify physical chooser input.
AppKit checks inspect real configured panels and their native filter controls;
they do not constitute an interactive sheet walkthrough.

OPEN LOOK's full `native_openlook_runtime_tests` now passes with the SDK text
patch; the former `update_value_offset` crash no longer reproduces. This focused
run does not requalify all historical tab-height or shutdown-allocation issues.
OPEN LOOK save panels keep file rows inactive by native design: matching names
remain visible for reference, and the destination is entered in the name field.

The earlier broader Motif `native_window_api_tests` run reported the existing
“clearing the override restores themed tab geometry” failure. Focused filter
API checks isolate this work without suppressing that unrelated assertion.
Existing narrow SDK allocation suppressions are unchanged. SDK compilation
may still report pre-existing XView font-source warnings.

Automated checks are not manual acceptance. Full physical-pointer testing,
overwrite-prompt choices, theme/scaling review, and multiple selection remain
NOT RUN unless explicitly recorded. No dialog scenario is closed merely by
compilation or synthesized callbacks.
