# Patterns: Input, Standard Dialogs, and Window Chrome

GTK editable combos avoid rewriting unchanged native text, which would clear
GTK's active popup row. They retain the native entry's caret and selection when
synchronizing a typed exact match with its popup. Ordinary keystrokes do not
rewrite unchanged text or reset an unchanged active index. Windows date/time
pickers retain their native segmented editors, with literal space fields
before and after the value; dates read the current locale's short-date pattern.
Property-grid outer right edges occupy a separate one-pixel canvas outside
the scrolling strip, including its native scrollbar painting.

Ruler paper and shared corners use the distinct `ruler` and `ruler_corner`
surface roles. Motif gives both native menu-bar paper, with menu-foreground
ticks, labels and edge marks; other backends retain header/panel defaults.
Native Motif modal windows inherit `XmDialogShell`
colors just like message boxes, including the foreground. Custom dialog
labels should obtain `theme::get_button_foreground_color()`, not hard-code
black; Vision's modal demonstration follows that rule.

This chapter describes the portable contracts for combo boxes, list boxes,
standard directory and message dialogs, and edge-attached rulers and status
bars. Public objects keep their state in C++; each backend adapts that state to
its native widget or to its existing native-theme renderer.

In GEM, an open combo popup owns both halves of a pointer gesture before
ordinary child hit testing or canvas capture. Selection is committed on
release. A release outside dismisses the popup without activating the child
underneath; the next fresh click resumes ordinary input. The backend closes
its popup state before invoking user callbacks and guards control/window
lifetime across selection and dropdown notifications. Editable and selection-only
GEM combos accept F4 or Alt+Down to open their popup; Up/Down changes the
highlight, Enter commits, and Escape cancels. Tab closes the popup and moves
to the next explicit stop. Popup commands precede the private text editor;
date/time proxy fields retain their own open/step/commit actions. GEM
commits update the private text editor before selection callbacks, so mouse
and keyboard selection display the new value immediately.

A document footer can be constructed with `status_bar(owner, content_canvas,
height)`. The private backend adapter chooses the canvas on GEM, so its
scrollbars remain outside the status strip, and chooses the window owner on
other backends. The ordinary owner-only constructor retains its existing
behavior. Host selection happens at construction; the canvas and owner must
outlive the status bar. The public control, theme painting and normal
non-client geometry are reused without application backend tests. Use the
active theme's status-bar height once the window exists.

Single-line editors, both combo styles and date/time pickers use the same
active-theme input height with vertically centered content. A taller bounds
allocation centers that standard-height field; multiline editors still fill
their bounds. GEM standalone form fields use a separate 24-pixel height;
embedded property-grid, toolbar and settings editors stay compact.
A status bar always occupies the outermost bottom strip, so
bottom toolbars appear above it regardless of construction order. Setting a
status bar's edge to another edge throws `invalid_argument`.

Classic adapters use the private editable-combo interface as the basis of
civil pickers. Window Maker composes its native field and arrow. Motif date
fields use the real XmComboBox text field, enclosure and arrow, redirecting
its posting action to the native-button calendar. The native combo paints
its pressed arrow and retains its border after typed edits. An Xt pointer
grab observes outside clicks; dismissal restores the previous dispatcher
and releases the grab before destroying the popup. Inside clicks still reach
the native day buttons. Time uses an XmForm containing an XmTextField and
two equal square XmArrowButtons, with colors and outer relief queried from
a real combo. GEM extends its real text editor inside the existing themed
combo. All three accept `DD.MM.YYYY` and `HH:MM[:SS]` and validate typed and
calendar proposals through the same availability policy. A second calendar
trigger click dismisses the popup. Motif time arrows target the selected
text component or insertion position: hours step by one hour, minutes use
the configured minute step, and visible seconds step by one second. Native
text updates preserve the selection and caret. Private callbacks are
published after peer allocation but before backend widget creation, so the
adapter can choose its native composition directly.
Motif and GEM search rows use their native text editor with a `Search:`
prompt and the existing tree for indented items and section headings.
WINGs uses a native WMList with standard scrolling and selection, a native
WMTextField and a Search: label. The supported list-row callback draws bold
black fixed sections and optional page icons; sections have no collapse
triangles. Page indentation is compact, and search/list spacing is six
pixels, matching the outer margins. Native WINGs date fields fit their date
text and arrow; their framed calendar is at least as wide as the field.
Motif settings outlines use eight-pixel indentation, half the ordinary tree
indent. Search, navigation and their gap have equal six-pixel outside spacing;
native checkbox labels start at the left edge.

Window Maker standard panels are centered after mapping with actual X11
desktop coordinates. `WMGetViewScreenPosition` subtracts top-level geometry
in the pinned SDK, so it cannot supply this origin. Motif panels center
using their final preferred dimensions in the map callback. GEM uses the SDK extended selectors and `form_alert`. AES supplies the
complete native layout, controls, editing and modal dispatch. Its panel
entry points have no owner-position argument, so placement follows the SDK
while the public dialog lifecycle and result remain portable.

## Athena field and popup adaptation

Athena single-line text uses `XawTextSinkMaxHeight()` rather than the legacy
font's ascent/descent. Sink line metrics include extra line spacing. The
portable field bounds include its native border, so centering uses the final
interior even when initial child management still reports a larger size.
Too-large margins can otherwise leave Xaw's line table empty: text remains
editable and copyable but has no displayed line. Centering is refreshed after
management and native resizing. Editable-combo fields use the same sink metric. Their Xt resize hook fits
the text and button column synchronously, including changes made before
realization, so joined picker fields do not retain their initial width.

An editable combo's exact typed match updates its portable selected index.
When opening its SimpleMenu, the adapter applies the matching SmeBSB item's
native left-bitmap checkmark and clears the previous mark. Pointer hover stays
under SimpleMenu's control and can move without changing the committed value.
Athena settings search uses a native Label `Search:` prompt and AsciiText;
search and navigation share six-pixel outer margins and separation. Refreshing
filter rows does not rewrite unchanged text or disturb its caret.

Date pickers extend the standard combo with a native-button calendar. Time
pickers split the same trailing button column into two Command widgets;
stepping commits typed input, targets the selected component or insertion
point, and retains selection through refresh. Hours step by one, minutes by
the configured minute step, and visible seconds by one. Availability policy
remains shared by keyboard, calendar, and arrow proposals.

## Settings navigation and civil pickers

`settings_sidebar` is a composite navigation and page host, with the same
borrowed-content convention as `tab_view`. A `settings_page` holds a positive
stable ID, title, uncreated content window, optional shared image, section
and enabled flag. Stream insertion and `add_item()` share the same model.
Selection uses IDs, never native row numbers. Zero clears selection. Mutation
functions update native presentation without emitting user signals.

Only the selected enabled page has native resources. Its `on_wnd_create`
handler recreates child controls on each visit; their C++ values survive.
Pages outlive the sidebar or are explicitly removed before deletion. Removing
or clearing destroys native resources and detaches pages without deleting
their objects. The requested sidebar width and `get_content_bounds()` define
the logical geometry. Sections are native headings or non-selectable text
rows; disabled proposals restore the previous selection.

Search is optional and hidden by default. `set_search_visible(true)` shows a
query editor; `set_search_text()` silently filters titles and section names
with the shared case-insensitive UTF-8 substring matcher. The selected page
stays open even when its row is filtered out or no rows match. Hiding search
suspends filtering while retaining the query. User edits emit `on_search_change`
after refresh. The Mac adapter uses `NSSearchField`; Windows uses WinUI
`AutoSuggestBox`. Other adapters reuse the existing native text editor above
navigation.

Granite navigation uses `GraniteSettingsSidebar` and a private `GtkStack` of
metadata pages. A private concrete GType derives from Granite's abstract page
class; no Vala source or native type enters the public API. Native manages the
real page windows. Its native sidebar CSS class enables the installed
stylesheet's row padding and colors. Granite 7's row grid receives a
six-logical-pixel icon/title gap only when its native column spacing is zero.
macOS has a dedicated `NSOutlineView` source list with native group rows,
`NSVisualEffectMaterialSidebar` and `NSSearchField`. Its reusable cells contain
AppKit text and image views; AppKit draws selection and focus. Workspace icons resolve lazy native image
representations into a Quartz premultiplied buffer, then convert to the
portable straight-RGBA format; an empty render uses the existing fallback. Other backends
reuse native image trees (Haiku outline, Motif container, GTK rows). GTK rows
create native texture-backed image widgets for optional page icons. The fixed
page host is clipped and excluded from overlay measurement, allowing a
client-filling sidebar to shrink after the window has been enlarged. Athena
composes native Label section headings and Toggle item rows in a framed host.
Insensitive headings/items use Xaw's text stipple; item text is indented and
selection fills the complete row. Search and navigation share six-pixel outer
margins. XView and WINGs use native text lists: their tree adapters require painting,
while the sidebar's flat navigation can remain native. XView retains optional image ownership but displays text only. WINGs uses its
native list row callback for optional icons and fixed bold section labels. SDL2 and GEM reuse
the existing themed tree and its input/scrolling contract.

Windows hosts the actual WinUI 3 `NavigationView` in a
`DesktopWindowXamlSource` island inside the sidebar panel. The peer owns the
island, native section/item objects, optional `AutoSuggestBox`, and image
buffers. An opaque UI-thread session initializes the App SDK bootstrap,
XAML application/resources and dispatcher. Native input is pretranslated by
WinUI; selection/search delivery is deferred and guarded against destroyed
windows. Events are revoked and islands closed before their parent HWNDs;
the UI session shuts down after the application loop. No WinUI types enter
the public API. The build and distribution dependency is documented in
[Build System](BUILD-SYSTEM.md#windows-vm-preparation).

`date_picker` and `time_picker` derive from `panel`; each keeps its values
and rules in portable C++. The panel's one opaque peer owns native picker
state. Dedicated widgets are hosted as native children of the panel, so
existing geometry, clipping and parent teardown remain applicable.
Granite supplies date/time widgets (a GTK seconds field extends its minute
editor); AppKit and Win32 supply their native date/time pickers. Haiku uses
the installed shared-kit `DateEdit`/`TimeEdit` through private SDK headers,
`libshared` and `localestub`, isolated in its platform adapter. Generic GTK
uses linked native entry/menu-button fields. Their arrow popovers contain a
GtkCalendar or hour/minute/second GtkSpinButtons. Typed ISO dates and 24-hour
times commit on Enter through the shared availability policy. Athena reuses
its editable-combo field and arrow, with a calendar assembled from native
Command/Label widgets; excluded dates are insensitive. Its time field replaces
the combo arrow with two native Command halves and steps the segment at the
caret. The remaining choice-based adapters compose the existing year entry and
month/day choices, or hour/minute/second choices.
A numeric year entry avoids materializing the entire 1601..9999 range.
The remaining choice-based adapters reuse their established input paths;
SDL extends its editable combo with a themed calendar and a time-specific
indicator override. Fields fit the stock-font formatted value plus text
padding and their button column, limited by the supplied allocation. Showing
seconds adds their text width. Two equal squares occupy the time field's
right edge; the same triangle mask is mirrored vertically for their arrows.
The editor width and pointer hits use that narrower column too. SDL's framed
search/navigation composition reserves the actual theme input height plus
one outer-margin-sized gap, avoiding a fixed search-row allowance.
OPEN LOOK composes native calendar buttons. AppKit editors retain
one enclosing field at the standard NSTextField intrinsic height, using the
native adaptive control background. AppKit baseline metrics align text with
a standard field after applying the native editor height. The enclosing field
clips native decoration; the time stepper's alignment edge meets its right
edge without an added gutter. Calendar image-cell padding is accounted for
separately so the painted symbol centers vertically. Dates use a text-only
editor without a stepper and include a borderless calendar-symbol button
inside that same field and
an `NSPopover` containing AppKit's calendar-style `NSDatePicker`; the same
validation applies to both. Time retains its native stepper inside the same
standard-height field.
Borderless read-only AppKit text fields/views draw no background, allowing
help and status text to share their containing page's native surface.

Dates are Gregorian civil fields in 1601..9999; times are wall-clock fields
within one day. They carry no time zone. AppKit's private UTC Gregorian
conversion preserves these fields through DST transitions without exposing
timestamps. Standard C++ arithmetic implements calendar validation and weekday
calculation because some maintained cross-toolchains lack chrono calendars.

Date availability combines inclusive limits, explicit dates, weekday
exclusions and a pure application predicate. Time availability combines
inclusive same-day limits, a minute step dividing 60 and a predicate.
Applications can define annual holidays, booking calendars or office hours
without adding country-specific policy to Native. Predicates run on the UI
thread; exceptions mean unavailable. Changing rules never silently moves the
cached value. `get_valid()` reports a value invalidated by new rules.

Value setters throw for unavailable proposals and remain silent. Native
proposals are validated before committing; rejection restores the native
widget and emits `on_rejected`, while accepted changes emit once after the
cache is updated. A native one-minute stepper move is translated to the
configured minute step. Hidden seconds are retained. GTK marks unavailable
calendar dates and explains the marks; native calendars without per-day
disabling reject selection, and composed day choices omit excluded dates.

Granite's date property can queue notifications until an active notification
handler returns. The adapter compares civil fields before setting it; a
temporary suppression flag alone would allow endless notification replay.
The SDK includes `gsettings-desktop-schemas` because Granite's time picker
reads `org.gnome.desktop.interface` to choose its clock format.

Vision's **Settings and pickers** window (`--settings`) exercises these
contracts with optional filesystem images, independent date/time pages,
weekend and annual-holiday toggles, explicit excluded dates, office-hour
limits, minute steps, seconds visibility and accepted/rejected status text.

## Combo boxes and list boxes

Athena lists synchronize their native column width with the viewport for
full-row selection. Its composite combo keeps its assigned Form dimensions,
and changing the arrow bitmap cannot shrink the MenuButton below the field
height. Pre-show graphics support status-metric lookup during creation.

GEMix paints open combo lists as the final overlay, inside a separate one-pixel
frame, so ordinary lists or editors below cannot cover popup choices. Its AES
menu tree uses the conventional root siblings for the bar and popup container.
File selectors use synchronous SDK `fsel_exinput`, `fsel_save` and
`fsel_directory`; messages use `form_alert`. The backend releases pressed
feedback before entering the SDK modal loop and repaints exposed Native
windows on return. The save selector owns overwrite confirmation; extension
completion checks the destination again only if it changes the chosen path.
Only the first configured filename pattern seeds the SDK selector; AES owns
the editable filter and mandatory save overwrite confirmation.

Embedded GEM editors draw only their interior so the combo frame survives
their standard input height. Time's two square indicators share a narrow
column with editor layout and caret-based stepping. Gray text uses the stock
font's checkerboard mask instead of disappearing into white monochrome paper.
Showing a window activates it immediately. A client activation click consumed
by AES is reconstructed once from `WM_TOPPED`; ordinary input and activation
input use the same press/release dispatcher. Custom resize cursors explicitly
invalidate the pinned SDK's cached system form before restoring the arrow.
Framed navigation reserves the actual search height plus six pixels, matching
its outside margins; tree headings keep a three-pixel inner inset.
Selector buttons themselves remain inverted while held and activate only on
release inside the original button. GEM list selection invalidates the list's
own region rather than relying on an application callback to repaint it.
Window destruction detaches its menu while AES/VDI are still live; AES removes
the bar and restores popup pixels before their backing tree is released.
GEM modal windows and AES message boxes use untitled `1011` enclosures
(black/white/black/black from outside inward). File selectors retain their
native titled, movable AES hosts.

`combo_box` supports `drop_down_list` and `editable` styles. Its item model,
selected index, and displayed text remain available before creation and after
native resources are destroyed. An index of `-1` means no list item is
selected. Selection-only text must identify an existing item; editable text
may contain any UTF-8 value.

Programmatic setters are silent. Native user actions first update the cache,
then enter the protected-compatible virtual event hooks
`on_native_selection()`, `on_native_text()`, and `on_native_drop_down()`.
Their base implementations emit `on_selection_change`, `on_text_change`, and
`on_drop_down`. Derived controls can add behavior and call the base hook when
the normal signal is still wanted.

Backends use their standard combo widget where one exists: Win32 `COMBOBOX`,
AppKit `NSComboBox`, Motif `XmComboBox`, WINGs popup and
text controls, and XView choice and text controls. Athena composes its standard
text, menu-button, and menu widgets. SDL2 and GEMix route the control through
their existing backend-owned theme and input systems.
Athena's text and arrow borders overlap by one pixel, leaving one divider.
Text margins follow the actual text-sink font metrics for vertical centering.
Its bordered popup anchors to the complete field, not the arrow, and menu
entries have full-width hit areas. Ordinary pointer motion highlights the
hovered entry without committing selection. Both click-then-click and
press/drag/release selection work. Selection updates the native text field before notifying C++
subscribers; selection-only fields also open when their text is clicked.
Athena menu titles and popups retain their individual borders; no extra rule
spans the unused menu-bar width. Menu callbacks detach before their owning
widget hierarchy is destroyed. Message dialogs center their native Command
button row using Form constraints, including after resize. Before mapping,
their shell centers over the owner's current screen position, falling back
to the X screen center when the owner is hidden. Requested shell bounds are
clamped to that screen; explicit position and gravity hints preserve the
placement when the window manager adds decorations. Modal shells and native
Athena open/save/directory panels share this positioning policy. Native
pointer and keyboard grabs keep owner decorations from reactivating the
blocked window. The top-level layout host follows shell dimensions without
renegotiating its children's preferred sizes, permitting grow/shrink cycles. They use X11-owned
copies of GEM's 32-pixel monochrome alert artwork, supplied to the native Xaw
Dialog icon resource; there are no GEM headers, libraries or runtime assets
in that path. Information/warning use the exclamation, question uses the
question mark, and error uses the stop sign.
Haiku composes native buttons, `BTextControl`, and `BPopUpMenu`. The editable
arrow child shares the editor paper and draws only the common native arrow;
it adds no second menu-field background or inner bezel. Its narrow hit area
centers the glyph and uses the native pressed background during pointer
tracking and while the menu is open. Native menu tracking latches a second
trigger click as dismissal, including quick repeat clicks. A selection-only
button paints through the system menu-field primitives;
editable mode places its arrow child inside one full-width native text border,
reserving editor space to keep text clear of the arrow. Both popup styles
open immediately below the field and match its width, rather than following
`BMenuField`'s selected-item overlay positioning. Presentation switching tests each
child's own hidden state, not inherited window visibility, and editing targets
are assigned after attachment to the window looper.
In Window Maker editable mode, the arrow-only native popup button is inset at
the right edge of the full-width native text field. It does not consume a
second control-sized region or extend beyond the field. Its WINGs menu remains
the width of the complete combo; the backend shapes only the visible and
clickable closed-button region down to the arrow and centers the disclosure
glyph within that region. Press and release repaint that same centered geometry
on an input-transparent overlay, so the native popup's synchronous selection
animation cannot reveal or leave its own off-center indicator behind.

The emulated interaction follows desktop combo conventions. The indicator is
a compact filled downward arrow on a content-colored button which remains
inset within the continuous outer frame. A selection-only field toggles from
the whole field; an editable field focuses text from its content and toggles
from the arrow.
Popups prefer the space below, fall back above, paint after ordinary sibling
controls, receive pointer input before any sibling they cover, retain a
complete one-pixel frame above their rows, and consume the outside click that
dismisses them. Both the closed value and popup rows select the stock control
font explicitly, so a prior sibling paint or a selection change cannot alter
their text size.

SDL2's fully painted editable field combines those actions: either the text
area or arrow toggles the popup, and the text area retains keyboard input.
Pointer motion through the popup moves one hot-row highlight without changing
the committed selection.

`list_box` is a descriptive alias of `list`, so existing list code and derived
classes remain source compatible:

```cpp
native::combo_box format(
    {"Plain text", "Markdown", "HTML"},
    native::combo_box_style::drop_down_list,
    20, 20, 180, 26);
native::list_box files({"README.md", "LICENSE"}, 20, 60, 240, 140);
```

The fallback `draw_control()` virtual paints the complete combo box. As with
the other controls, overriding it replaces that stage; the library does not
paint a second default pass afterward.

## Filesystem resources

`file_icon` turns a `std::filesystem::path` into an exact-size square PNG.
`from_path()` uses `std::filesystem::is_directory()` to select the entry type.
For a destination that does not exist yet, `for_file()` and
`for_directory()` state the intended type explicitly. The returned
`file_icon_source` distinguishes an operating-system image from the shared
attributed generic file and folder PNG fallbacks.

Linux resolves PNGs through the current Freedesktop icon theme and its
inherited, Adwaita, and hicolor fallbacks. Windows renders the Shell icon,
Haiku renders the Tracker icon, and macOS renders the `NSWorkspace` file icon.
Each adapter transfers only RGBA pixels into shared code; the public class
contains no native handle.

`special_directory::detect()` refreshes the process snapshot of conventional
locations. Its values use `std::filesystem::path` and cover home, desktop,
documents, downloads, music, pictures, videos, public and template folders,
applications, fonts, configuration, application data, cache, and temporary
storage when the platform supplies them. Linux reads the XDG base and user
directory configuration through standard streams, Windows uses Known Folders,
Haiku uses `find_directory`, and macOS uses Foundation search paths. Detection
does not create or require the returned directories. A second `detect()` may
invalidate pointers returned by `at()` or `find()`.

`configuration` resolves to `$XDG_CONFIG_HOME` (or `~/.config`) on Linux,
including GEMix, Roaming AppData on Windows, `~/Library/Preferences` on macOS,
and Haiku's `B_USER_SETTINGS_DIRECTORY` (normally `~/config/settings`).
Earlier Haiku builds returned the parent `~/config` directory; applications
that saved files there must choose their own migration policy.
For typed persistent preferences, use
[`configuration<T>`](CONFIGURATION.md), which selects the OS store and handles
reads, writes and caching. `special_directory` remains directory discovery for
application-owned files, accessed with `std::filesystem` and standard streams.
`settings_sidebar` supplies settings-window navigation.

## Standard dialogs

`directory_dialog` extends the existing `file_dialog` state and modal-session
contract. It accepts an initial folder and optionally requests multiple
folders, then reports `accepted` or `cancelled` through `on_modal_close`.
`get_path()` returns the first accepted folder and `get_paths()` returns all
folders supplied by a capable platform chooser.

```cpp
native::directory_dialog folder(window, "Choose workspace");
folder.set_initial_path("/projects");
folder.on_modal_close.connect([&](native::dialog_result result) {
    if (result == native::dialog_result::accepted)
        open_workspace(folder.get_path());
    return true;
});
folder.create();
folder.show();
```

The existing `open_file_dialog` and `save_file_dialog` remain the standard
file-open and file-save APIs. All three chooser objects must outlive an active
native session because some platforms complete asynchronously.

SDL2 consistently uses one library-owned themed browser for file open, file
save, and folder selection. Its path handling, traversal, metadata, and
wildcard matching use the C++ standard library. The window has a Places
table populated from `special_directory`, icon-only back/forward/up
navigation, and a clickable, horizontally eliding breadcrumb. The address
editor occupies the same bounds: a double click toggles between breadcrumb
and direct path modes, while Ctrl+L also opens direct editing. Entering direct
mode places a normal caret without implicitly selecting the complete path, and
switching views preserves uncommitted path text. The main
Name/Type/Size `table_view` and Places rows use decoded
`file_icon` PNGs; file icon lookup is cached by type so large folders remain
responsive. Its classic scrollbar moves through one continuous directory
listing and supports arrows, trough steps, wheel input, and thumb dragging;
the browser never paginates the directory. A single click selects an entry, a
double click enters a folder or accepts a file, and Enter works in the focused
location, filename, or table. File modes keep location and filename in
separate fields; Ctrl+H toggles dot-prefixed hidden entries. The browser also
provides filtering, validation, default save extensions, and overwrite
confirmation. Completion releases capture and returns keyboard focus to the
owner.

`message_box::show()` is synchronous and owner-modal. The button sets are
`ok`, `ok_cancel`, `yes_no`, and `yes_no_cancel`; the result is one of `ok`,
`cancel`, `yes`, `no`, or `none`. Information, warning, error, and question
icons are semantic requests that the backend maps to its standard alert.
SDL2 uses a library-owned modal alert with the same stock control font, panel
surface, semantic icon, and `button` implementation as the rest of its UI. Its
information, warning, error, and question badges come from an attributed,
embedded PNG set, so they do not depend on SDL_ttf glyph coverage or
procedurally approximated marks. Window Maker places the same attributed
semantic badge in its native WINGs alert, preserves the alert's fonts, layout,
and buttons, and applies the requested title to its native frame. Its private
modal dispatcher continues owner expose handling and deferred Native
callbacks. SDL's synchronous wait
continues to process paint, pointer, keyboard, resize, and close events before
restoring the owner.

```cpp
const auto answer = native::message_box::show(
    window, "Save changes before closing?", "Editor",
    native::message_box_buttons::yes_no_cancel,
    native::message_box_icon::question);
```

## Non-client edge strips

`non_client` is the common base for window-owned elements that consume an
edge instead of participating in child layout. Visible elements reserve their
extent from `wnd::get_client_bounds()`. Layout managers receive that reduced,
host-relative rectangle. Hiding a strip or changing its extent immediately
relayouts children and invalidates the host.

Strips stack inside the host's chrome area rather than its raw bounds, so a
host that owns permanent edge furniture of its own keeps them inside it. On a
`canvas`, whose scrollbars take the outermost edges, a horizontal ruler
therefore stops before a visible vertical scrollbar instead of running under
it. See [Structural Panels and Paintable Canvases](PATTERNS-PANELS-AND-CANVASES.md).

The strips are ordinary C++ members owned by the application. They attach in
their constructor and detach in their destructor; the host never deletes
them. They paint through the graphics context supplied by the current window
paint event.

## Rulers

A `ruler` may occupy any edge. Top and bottom rulers are horizontal; left and
right rulers are vertical. `set_origin()` defines the value at the strip's
first pixel and `set_units_per_pixel()` defines the scale. Minor and major
tick intervals are expressed in those same units.

```cpp
native::ruler horizontal(window, native::window_edge::top, 24);
native::ruler vertical(window, native::window_edge::left, 30);

horizontal.set_origin(-20)
          .set_units_per_pixel(0.5)
          .set_minor_tick(5)
          .set_major_tick(25)
          .set_edge_visible(true)
          .set_track_mouse(true);
horizontal.on_tracking.connect([](double value) {
    update_coordinate_readout(value);
    return true;
});
```

Tracking observes host pointer motion and emits only when the tracked ruler
pixel changes. The protected virtual stages `draw_background()`,
`draw_tick()`, `draw_label()`, `draw_edge()`, and `draw_tracker()` perform the
actual default drawing. The optional edge is the bottom rule for horizontal
rulers and the right rule for vertical rulers, using the tick color. A derived
ruler can replace one stage and call its base implementation when it wants the
standard appearance plus an addition.

## Status bars

`status_bar` reserves the bottom edge. `set_text()` displays one flexible
part. `set_parts()` accepts ordered `status_bar_part` values; a positive width
is fixed and width zero shares the remaining width among all flexible parts.
The status bar spans the full window width and owns both lower corners; side
non-client strips stop above it.

```cpp
native::status_bar status(window, 22);
status.set_parts({{"Ready", 0}, {"Line 12, Column 4", 150}});
```

`draw_background()` and `draw_part()` are protected virtual stages and contain
the default themed painting. Status bars and rulers use semantic theme
surfaces and the active backend palette, rather than hard-coded visuals from
another desktop. Painted status parts use the gray panel/chrome role with
theme highlight and shadow edges, leaving white content surfaces for editors
and item views.

Windows hosts `STATUSCLASSNAME` for the exact base `status_bar`, maps portable
parts through `SB_SETPARTS` and `SB_SETTEXT`, and lets the common control own
the size grip and painting. The peer stays above its sibling controls and
enables sibling clipping, protecting both painting and hit-testing in the
reserved strip when the host becomes smaller than its controls.
Derived status bars stay on the painted path so
their protected-stage overrides continue to work.

The Haiku backend uses its native compact status-view recipe: a system
flat panel background, dark top rule, short internal dividers, panel text, and a platform
theme height that aligns with the titled-window resize marker. That height is
distinct from the smaller scrollbar extent. `BStatusBar` is Haiku's progress
indicator; it does not represent this text-only multipart window strip.

Vision exposes these APIs under **Window -> Input and window chrome**.
Its status strip uses `theme::get_status_bar_height()` after window creation.
GEMix follows Gemscape and Ted's `gemctl_chrome_layout` band metric:
`max(12, char_h + 4, box_h - 2)` (20 pixels with the pinned SDK).
This is the application status height, not the taller AES title strip.
Its GEM status parts draw top and leading divider lines only: the surrounding
window supplies the bottom/right enclosure.
Window-owned GEM status bars span the normalized client width. The adapter
excludes the inner rule of legacy four-pixel compact frames; corrected SDK
one-pixel frames use the reported work rectangle directly. No status cutout
is needed. SDK 1.5.2 removes the old gutter and grip strokes with the
[GEM-side correction](../../notes/BACKEND-OPEN-ISSUES.md#gem-compact-frame-gutter-2026-11-10).
Native-scrollbar windows and nested document hosts keep their bounds.
For automated desktop smoke tests, `vision --input-chrome` opens the same
window immediately after the application enters its normal event loop.

Dense ruler scales retain every configured minor and major tick, while
labels are spaced using measured text width to avoid overlap on either
axis. Painting is clipped to the ruler strip and restores the caller’s
graphics state. Choose a strip extent that leaves room for the font above
the ticks (Maestro uses 32 pixels for one-pixel minor/eight-pixel major ticks).

## Compact property grids and edge toolbars

`property_grid` composes a structural panel, separate canvas regions for
labels, the value background, frame edges and the right scrollbar, and existing text/check/combo
controls. The value canvas is the editors’ native parent, so its painting and hit
testing cannot cover a sibling editor. Label, frame and scrollbar regions
do not overlap editor input. The value fields
and labels use the control-host background. Property rows have unique string IDs and
`property_value` values (`std::string`, `double`, `bool`, or custom `std::any`). A choice row
stores one of its declared strings. Invalid types, non-finite numbers,
duplicate IDs, and unknown choices are rejected before changing the model.
Programmatic setters are silent; `on_change` reports a committed user edit.
Intermediate numeric text such as a lone minus sign leaves the last committed
number intact. Read-only rows use read-only text. The automatic row height accommodates the control font plus six pixels and
the native editor/check height plus two pixels. Explicit heights cannot shrink
below that floor. A light dotted grid continues across labels and values.
Labels occupy half the viewport unless `set_label_width()` overrides it.
Only complete visible rows have editor resources. Scrolling preserves
committed values when those resources are recreated.
Win32 property choices retain their native combo popup and arrow; native
owner-draw notifications supply control paper behind the selected value.

A `toolbar` attaches like a ruler, at top, bottom, left, or right. Multiple
bars at the same edge stack in attachment order. Its canvas owns pointer
input and paints the main-menu background and arrow-free toolbar-button primitive.
The window creation/configuration path creates that surface even if an
application consumes the create signal. Painting does not create children.
On Windows, stock bars use the flat toolbar common control; on Haiku they
use BToolBar with native flat buttons and oriented separators. Haiku reserves
the native layout's minimum cross-axis size plus its surrounding border inset,
and updates that layout synchronously when icons or orientation change.
On macOS, exact stock bars create flexible-height native flat `NSButton` tools and
`NSBox` separators during configuration. AppKit owns pressed/checked feedback,
keyboard interaction, disabled appearance and template-image tinting. Native
cell measurements reserve enough width for complete toolbar labels and images. The
portable bar can appear on any edge and several bars can share an edge, so it
does not replace a window's single titlebar-owned `NSToolbar`. Derived bars
retain their painting hook. Stock rounded AppKit buttons keep native bezel
painting for every edge mask; changing border sides only changes clipping.
Momentary buttons emit commands; toggles flip; exclusive tools select one
member of their named group. Setters emit no commands. Disabled tools reject
activation, and releasing outside a pressed tool cancels it. Each bar owns
its tools and shares immutable icon images. `set_icon_size({24, 24})` changes
the image box and grows or shrinks the strip, retaining its padding; 16x16
and 32x32 also work. All neighboring strips move in the same configuration
pass. Horizontal bars span the window width and side bars stop between them.
The image and label are centered together; transparent pixels retain the
menu background. Black monochrome icons use the menu foreground when selected
or disabled, retaining their alpha mask so classic inverted menus remain legible.
Font measurement does not obtain a child-window graphics
context, since composited backends can share the top-level renderer.
Changing edge preserves items and selection. Overflowing tools are clipped;
use additional bars when more strip space is needed.

Mac rounded-button edge masks use the intrinsic native control height and
AppKit alignment rectangle rather than trimming the outer view margin.
The same clip applies to native painting and layer composition, so disabling
an edge removes the inset bezel while retaining AppKit's rounded drawing.

Controls and non-client strips expose `set_border_sides()`, defaulting to
`border_sides::all`. It applies to the outer frame, preserving inner separators
and indicators. A Windows status bar with a partial mask uses the shared
painted path; the default retains the native common control. Vision's
**Properties and toolbars** window (or `vision --properties`) demonstrates all
five property kinds, including a custom color canvas, individual border toggles, multiple edge bars, and all
three icon sizes.

Custom dropdown rows use `property_drop_down::to_text`, `create_content`, and
`content_size`. The factory returns an uncreated window, which the grid owns
and hosts in an independent titleless popup. Content can be a standard control
or a derived panel/canvas with its own children. Its commit callback publishes
a typed value after native event dispatch; Cancel and source-row destruction
discard unfinished edits. Programmatic updates refresh the converted text
silently. `std::any` payloads notify on every accepted commit because arbitrary
C++ types have no universal equality operation.

Native checkboxes retain their assigned compact width across label changes.
Row separators use exactly one filled pixel row. WINGs clips and centers its
native text line within a cell; Haiku resizes and centers the text rectangle
when the grid changes dimensions after creation.

Picker widgets use the standard input height; macOS keeps compact intrinsic
widths. Haiku dates also keep their native preferred width, including the
accessory and complete date segments, capped by the allocation. Both fields
match BTextControl height and use native font metrics for text centering.
The date field contains a flat calendar dropdown button
in place of arrows; time keeps equal-sized native arrows. BCalendarView supplies
month navigation and native disabled-day painting. The popup anchors to the
whole field's bottom-left and is at least that field's width. Its minimum
leaves seven readable day columns, so a narrow editor never squeezes the
calendar. Month buttons are compact native squares. The internal trigger
uses document paper and the same public native arrow painter as both combo
styles, avoiding a second idle menu bezel. Measured date separators remove
fixed spacer cells. The calendar arrow retains its native pressed highlight
until dismissal; a second arrow click closes it. Deactivation over the pressed
trigger lets that click close the existing popup rather than reopen it.
Messenger identities reject delayed close notifications from older popups. The Haiku navigator has
equal outer margins and native frames around both its search field and white
outline-list viewport.
Single-line BTextView controls center their actual text line after resizing.
Haiku file panels center after BFilePanel::Show has applied its native
placement. Docked status chrome retains its top rule and internal dividers,
omitting the outer left/right rules.
GraniteDatePicker displays the initial date and accepts typed locale dates
(or ISO dates) on Enter, through the same acceptance policy as its calendar.
GTK calendars retain native labels and apply insensitive states to unavailable
current-month days; rejected proposals still restore the cached value.
Optional search uses the full navigator width and includes a magnifier.
GTK's editable combo uses its native GtkComboBoxText rather than a separate
entry beside a full dropdown. Matching typed text selects the native list item.

Visible-owner macOS message boxes use native NSAlert sheets, preserving the
synchronous result while AppKit attaches and positions the alert on its owner.
While it waits, the call dequeues and dispatches AppKit events itself, as
`-[NSApplication run]` does; running the run loop alone would only queue
clicks and keys, so the sheet could never be answered. The sheet blocks only
its owner. A hidden owner uses AppKit application-modal presentation.

Vision supplies embedded Font Awesome Free navigation tiles on every backend.
The AppKit sidebar allocates 24-pixel images in 32-pixel page rows. Native
selection retains the original full-color image. Attribution and regeneration
are documented in `src/assets/navigation/README.md`.

SDL editable combos embed the existing single-line editor. Clicking text
positions its caret; the square arrow opens or closes its popup. Exact-match
selection, clipboard replacement and popup choices share one text value.
Date pickers extend this field with an aligned, themed calendar; excluded
days are disabled and Enter validates typed `YYYY-MM-DD`. Time uses one
`HH:MM[:SS]` field and two arrows in the combo button column. The caret
chooses the stepped part, and minute changes honor the configured step.

SDL settings search and its framed tree share six-pixel outer margins. The
search editor reserves space for a magnifier without changing stored text.
Tree indentation is ten logical pixels, half its previous derived pitch.
Vision's read-only help/status editors retain their standard text-control
border and paper.

OPEN LOOK settings search uses a native labeled `PANEL_TEXT` with `Search:`
and six-pixel outer spacing. The framed `PANEL_LIST` indents page labels;
section rows use a bold native font and inactive appearance. Editable combo
notifications synchronize their complete text and native choice-menu
selection after XView finishes its edit, preserving the native caret.
Editable combo text items carry a private callback association to their
portable control and install the shared Panel keyboard handler, including
inside picker Panels that contain no standalone text editor. Tab and
Shift+Tab therefore traverse from the actual caret; editable-combo focus
selects the text rather than the abbreviated-menu arrow. Picker inner combos
retain order zero and use the enclosing picker's stop when traversing.
These callback associations are cleared before text replacement/destruction.
An editable combo’s abbreviated-menu item owns its attached `PANEL_ITEM_MENU`.
Replacing or destroying the item lets XView release that menu; Native does
not queue a second menu destruction. An unattached menu from failed item
creation is released explicitly.

OPEN LOOK dates use the same text/abbreviated-menu field with `DD.MM.YYYY`
text and a popup built from native Panel buttons and labels. Unavailable days
are inactive. Its time field accepts `HH:MM[:SS]` and uses two native image
buttons in the combo button column, stepping by the configured minute step.
Typed values pass through the same shared availability policy as calendar
and arrow input.


## Application lessons

The public construction sequence is taught separately from adapter details:
[choices and dialogs](../programming-native/17-INPUT-DIALOGS-AND-WINDOW-CHROME.md),
[settings and civil pickers](../programming-native/21-SETTINGS-AND-PICKERS.md),
and [toolbars and property inspectors](../programming-native/22-TOOLBARS-AND-PROPERTIES.md).
Each has a complete small program. The
[control index](../PROGRAMMING-NATIVE.md#find-every-control) identifies concrete
controls, aliases, and extension bases for application authors and generators.

Motif property values use black foreground and the common control font,
including boolean, native choice and arbitrary-dropdown entries. Entry
backgrounds match the light value surface. Arbitrary
property content posts from a real selection-only XmComboBox, with the same
border policy as a choice row. The shared custom-dropdown field inherits its
editor's border mask, so embedding cannot add a second enclosure.

GTK editable-combo indices and text synchronize as before, and native popup
focus is moved to the matching row on mapping. GTK 4.14 otherwise focuses the
first row when posting, independently of the combo's active index. OPEN LOOK
PANEL_TEXT and PANEL_MULTILINE_TEXT use the same native control font, including
the multiline TextSW view. OPEN LOOK search uses a regular-font Search:
prompt. Because its nested structural Panels are Frame siblings, mapping a
page restores parent-before-child stacking, keeping lazily created pickers
visible above their page.

GEM and Athena date/time fields fit the formatted text, half-character
horizontal text margins, their frame and arrow column within the allocated
bounds. Seconds visibility updates that width. Athena's two time buttons
are equal squares in a half-height column; its native calendar shell explicitly
uses the standard arrow cursor. Motif dates retain ordinary native combo
styling; the calendar popup has its own native shell border. Its time
field uses two equally sized native arrow buttons. Ordinary checkboxes and
radios retain their native ToggleButton font resources; property-grid values
use the common control font and black ink, including choice/dropdown entries.
Their backgrounds are adjusted together with the foreground. Native text widgets keep an I-beam over their entire view
without depending on initial pointer position.

GEM modal ownership continues to block parent commands, but does not dim
all parent buttons. Actual unavailable buttons still use disabled ink.
GTK vertical toolbars paint empty button bezels through GTK's CSS frame
renderer at the actual item dimensions; separate icon and label layout
does not crop a minimum-width widget snapshot.


OPEN LOOK search/list spacing uses the actual native search item rectangle,
with a six-pixel gap matching the outside margins. Date/time fields measure
their native value font and reserve a character of space on each side before
the arrow. Time stepping reads the chosen native text component and restores
its caret and primary selection after geometry/value updates. The two internal
time-step Panel buttons explicitly disable `PANEL_ACCEPT_KEYSTROKE`; they
remain mouse actions, outside native traversal, without a focus arrow during
press or release. The editor retains the caret. Both image buttons use equal
native dimensions and mirrored two-row arrow glyphs. The pinned XView
SDK has no public PANEL_TEXT insertion-position property or pixel-height
PANEL_LIST viewport property, so this private
adapter uses its native text/list-state headers; the C-only operation named
`delete` is renamed only while that header is included. Native editing and
painting still belong to XView. WINGs time fields likewise fit their text
and native arrow column, growing when seconds become visible.
Its paired time buttons retain WINGs relief and palette, with equal button
heights and an intervening spare pixel when the available height is odd.
Both glyphs use the same pixel rows in reverse order, with mirrored vertical
placement. X11 filled-polygon edge inclusion otherwise makes nominally
identical up/down triangles visibly unequal. Native-window pixel checks
verify matching glyph masks at even and odd control heights.


Motif text editors disable automatic width/height resizing and reapply their
allocated bounds after font/margin resources are assigned. Value updates
therefore preserve the native input window beneath the entire visible field;
its I-beam covers the right edge as well as the text. Combo text children
also disable independent width resizing because their native combo owns layout.


Inspector recognition follows nested canvas value hosts, including the extra
canvas wrapping an arbitrary-dropdown field. This keeps its native inner
field's font, colors, geometry and border policy aligned with ordinary choice
rows. The lookup stops at other container types and does not cross an owned
popup's top-level boundary.


The native XView list's whole-row frame sizing is implemented in upstream
[`p_list.c`](https://sources.debian.org/src/xview/3.2p1.4-28.1/lib/libxview/panel/p_list.c).
The adapter preserves that row pitch and extends the native viewport's bottom
frame and scrollbar to the available height, rather than stretching row text.


Motif time arrows use equal odd-sized native ArrowButton squares, centered
vertically as a pair. Their flat native arrow glyphs avoid directional relief
and even-pixel rounding differences; the surrounding button relief stays
native. Tests compare both button geometry and the visible glyph extents.


OPEN LOOK time stepping guards the picker's resource generation while
committing typed text. If an application time-change callback destroys the
window, the button callback returns before touching the released picker state.

## Application resource packs

Named application assets use `native::resources`, independently of the OS
`file_icon` service. See [Resource packs](RESOURCES.md) for types, profiles,
fallback ranking, manifest compilation and binary file/memory ownership.


## Hosted toolbar lifecycle and ruler gestures

`tool_kind::control` borrows a unique control pointer; its C++ object must
outlive the toolbar. An already-created control must already belong to that
bar's internal surface. Removing it destroys and detaches the native child,
while hide/show recreates its resource with cached C++ values intact. Changing
between native tool buttons and hosted controls recreates the internal
surface so old native controls cannot cover the new layout. Hosted controls
do not emit sticky toolbar commands. Native Win32/AppKit/Haiku buttons remain
active for bars without hosted controls; mixed bars paint tools and host the
ordinary native child controls.

Ruler release commits the final snapped value even without a final motion
event. Focus/capture cancellation, hiding, edge changes and owner teardown
silently clear pending gestures. The inherited `pointer_cancel()` hook is a
silent state reset, not a user callback.


WINGs file dialogs own a native panel for each modal transaction. The adapter
calls `WMFreeFilePanel` after collecting its result, before notifying portable
accept/cancel handlers, including cancellation and exceptional exits. This
releases the panel's observer hierarchy instead of retaining it until process
shutdown. The patched SDK supplies matching font/text/browser resource cleanup;
standard dialogs and controls remain native WINGs widgets.

For a full document window, also call `window.set_scroll_content(&document)`
before window creation. On GEM the real AES frame then owns the scrollbars;
the document status strip ends exactly at its work-area boundary. No extra
canvas scrollbar track or bottom padding is reserved. The same application
call retains existing canvas controls on other backends.

Settings and picker controls inherit explicit positive `tab_order` values;
zero excludes a stop. Windows settings islands enter through WinUI's native
focus-navigation request and leave through the shared traversal contract.
They do not build a second order from Win32 `WS_TABSTOP` flags. See
[window traversal](PATTERNS-WINDOWS.md#explicit-keyboard-traversal).

GEM picker keys reach composition callbacks before the private text editor.
Up/Down steps the caret component, Enter commits, and F4/Alt+Down opens the
date calendar. A peer marker requests a plain one-pixel calendar frame;
GEM work/client conversion and painting use the same width. Other untitled
and modal hosts keep their dialog frame. Calendar arrow navigation retains
a pending date; Enter commits, Escape cancels, and both restore field focus.

SDL file selectors use explicit Tab/Shift+Tab stops for navigation buttons,
Places, files, filename and action buttons. Ctrl+L exposes the location field
at its reading-order position; hiding it removes its stop. Save initially
focuses the filename, Open the file list. Enter/Space activates a focused
button; Enter in location/filename retains navigation/accept behavior.
The SDL selector's initial size is capped to the owner's display work area
(with a 640 by 420 logical-pixel minimum), and its centered position is clamped
to that area. Resizing cannot shrink below the content minimum.

SDL message boxes preserve paragraphs and wrap text in a read-only, keyboard
scrollable editor instead of clipping a single line. Height follows the text
up to the display height. Explicit tab stops include the message and buttons;
Enter/Space activates the focused button, while Escape keeps dismissal behavior.

OPEN LOOK multiline focus uses the child window of its `PANEL_MULTILINE_TEXT`
item (`PANEL_ITEM_NTH_WINDOW`), with an absent-window guard. The item is not an
Openwin container and cannot be focused through `OPENWIN_NTH_VIEW`.
