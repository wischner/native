# OPEN LOOK picker window close — 2026-12-07

User report: open Settings and Pickers, switch to Dates, open and close the
calendar, switch to Time, press Up and close the window. Its controls
disappear, but its frame remains. This extends COL-001, previously reproduced
by clicking the navigator's empty area and then the page before olwm Quit.
Related scenarios: [UAT-APP-010](../APPLICATION.md) and
[UAT-SET-003](../SETTINGS-PICKERS.md).

## Cause and repair

The older Settings reproduction failed again before the fix in the real
Docker/Xephyr/olwm session. GDB traced the invalid-object warning to XView's
Panel destruction: its shared frame focus indicator was still parented to a
retiring Panel, so `FRAME_NEXT_PANE` followed an already-destroyed focus target.
Frame teardown now hides and reparents that indicator to the frame before
destroying any owned windows or child controls.

The reported calendar/time sequence then closed correctly, but exposed two
`Notifier error: Unknown client` warnings. GDB traced these to a second menu
destruction in the combo adapter. XView's item destructor already releases
the attached `PANEL_ITEM_MENU`; Native now lets it do so during replacement,
failed creation cleanup and final teardown. Unattached menus are still
released explicitly. No public API or control classification changes.

## Verification

The `docker-openlook` target builds successfully with GCC Debug and
ASan/UBSan using `native-openlook-sdk:3`. The full Docker/Xvfb suite passes
**53/53**, with runtime `ASAN_OPTIONS=detect_leaks=0`; the dedicated allocation
fixtures retain their existing CTest sanitizer settings and narrow
suppressions. No suppressions were added or broadened.

`native_openlook_settings_quit_tests` is now an ordinary passing test, with
its former `WILL_FAIL` removed. New `native_openlook_pickers_quit_tests`
performs the reported calendar open/close, page switch and time increment.
The existing collection session test also passes. All three require complete
frame removal, a surviving main window and clean exit after the main window's
own olwm Quit. They also reject stale XView resource warnings.

Captured picker steps were inspected: the calendar opens and closes, the
Time page appears and Up changes 09:30 to 10:30. The final session logs contain
neither the invalid-object nor the unknown-client warning. An X server
temporary-directory ownership notice remains unrelated to Vision teardown.

Local evidence:

- Build: `build/openlook-settings-close-build.log`.
- Full suite: `build/openlook-settings-close-tests.log`.
- Before-fix Settings failure: `build/openlook-settings-close-before/`.
- GDB traces: `build/openlook-settings-close-trace/` and
  `build/openlook-pickers-close-trace/`.
- Final sessions: `build/linux-openlook/tests/openlook-settings-session/`,
  `build/linux-openlook/tests/openlook-pickers-session/` and
  `build/linux-openlook/tests/openlook-session/`.
- Picker step captures: `step-1.xwd` through `step-5.xwd` in the final
  picker session directory; inspected PNGs also remain in
  `build/openlook-pickers-close-after/`.

These are automated desktop regression results and assisted capture review.
User acceptance on the F5 desktop, including reopening the window, remains
pending. The separate historical SIGTERM process-death failure and broader
unsuppressed exit allocations are not qualified by this close fix.
