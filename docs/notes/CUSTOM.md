Table-divider audit (2026-11-28): existing table control kinds are unchanged.
Windows, macOS, GTK's native column view and Haiku's materialized column list
retain native header dragging. The **H/C** painted table paths on Athena,
Motif, OPEN LOOK, Window Maker, SDL2, GEMix, GTK/elementary custom modes and
Haiku virtual mode share peer-owned divider gestures and rendered-geometry
hit testing. Scoped capture and native host gestures supply pointer transport;
no new emulated control
or public backend state was introduced. Both table-wide and per-column
resize flags and width limits are honored.

# Native Versus Custom Control Audit

OPEN LOOK edit-form focus review (2026-12-07): combo and picker classifications
are unchanged. Editable combos focus their native text item and route keys
through a private companion-item association. Picker inner editors remain
zero-order controls and traverse via their enclosing picker; menu arrows and
time-step buttons add no traversal stops. The actual Vision form is exercised
with XTest keys and native focus queries.

OPEN LOOK close review (2026-12-07): existing control kinds are unchanged.
Frames detach the shared XView focus indicator before destroying child
Panels, and combo items own their attached menus without duplicate cleanup.
The Settings/calendar/time-step session now closes the whole frame; see the
[fix report](../uat/runs/2026-12-07-pickers-close.md).

OPEN LOOK time-step review (2026-12-07): the time picker remains **H**. Its
two internal XView image buttons explicitly disable keyboard acceptance;
they are mouse actions and cannot add native tab stops or focus arrows.
The editor keeps its component caret. Native dimensions and mirrored glyph
pixels are checked across height and seconds-visibility changes.

OPEN LOOK button review (2026-12-07): command buttons retain their **N** kind.
Local SDK 3 uses published SDK 1.7.0 and routes XView Panel command captions
through `olgx_draw_button_aligned()` with `OLGX_ALIGN_CENTER` on both axes.
The Native theme uses the same function for command and toolbar buttons.
Native sizing, input and state feedback remain owned by XView/OLGX; changing
a live caption preserves its allocated width. Menu alignment is unchanged.

OPEN LOOK canvas scrollbar review (2026-11-25): `canvas` scrollbars moved
from library-painted tracks to real XView `SCROLLBAR` objects; the canvas
stays **H**. Fyodor's document canvas showed the emulated arrow/trough bar
instead of the OPEN LOOK elevator and cable.

OPEN LOOK canvas stacking review (2026-11-25): existing canvas, toolbar,
and tab classifications are unchanged. Showing a canvas raises its visible
portable descendants in parent-before-child order because their XView Panels
are Frame siblings. This keeps a document's hosted sheet-tab bar visible.

OPEN LOOK hosted-text review (2026-11-24): native Panel text fields retain
their **N** implementation. Keyboard dispatch publishes the windowless caret
item as the portable focus owner before delivering keys, so a toolbar canvas
cannot consume text intended for its native field. Blaise's XTest search,
clear, selection and resize checks exercise this path.

On OPEN LOOK, opening an owned window focuses its first eligible positive
tab-order control after the window manager maps it. Hidden, disabled and
uncreated controls are skipped. Reopening repeats this selection; showing
an already-visible window preserves its current focus. With no eligible
tab stops, focus is unchanged. Other backends retain their existing behavior.

OPEN LOOK consumer desktop review (2026-11-24): existing **N/H** control
kinds are unchanged. XView keyboard mode supplies native focus indicators,
but buttons, checks, radios, lists and choice stacks admit keyboard focus only
with a positive explicit tab order. Toolbar choices and menu buttons have no
focus arrow. Live tab-order changes and combo replacement preserve this rule;
clearing an active tab stop releases its caret. XView mouse preview can draw
an arrow without keyboard eligibility, so unordered items restore the real
caret indicator after native event dispatch. Mouse activation remains native.
Text editors retain their
ordinary typing caret. Explicit panel focus also updates XView's remembered
primary item, so returning from a table to a checkbox or button does not
restore an earlier text field (consumer focus audit, 2026-12-06). The Panel handler delivers physical keys to its actual
caret item. Choice stacks center their native rectangle inside the
portable bounds, including after item replacement. Toolbar separators draw
no rule. Menus use inactive blank native rows because XView stores
`MENU_LINE_AFTER_ITEM` without rendering it.


OPEN LOOK menu spacing review (2026-11-24): menus retain their **N** kind,
using XView Panel buttons and native popup menus. The menu panel now follows
the standard `window_fit_height()` API. Compact DeskSet sizing is supplied
by the updated XView library; Native has no private sizing override. Vision's
painted client-boundary strip is an application diagnostic.

GEM colour composition review (2026-11-17): existing **C** painted controls
and **H** document canvases retain their classifications. Their work-area
painting now composes into peer-owned RGBA images and uses the SDK's BGRA
presenter. Native AES frames, menus and associated **N** scrollbars remain
native. This changes presentation, not control ownership or input semantics.

Consumer patch review (2026-11-17): Motif split panes commit resolved geometry
without recursive Xt negotiation, and collection scrollbars stay inside their
collection hosts. OPEN LOOK frame-owned collections include nested pane
offsets; multiline focus targets the Panel item's actual child window.
Haiku collections resolve their parent using the child identity. These repairs
retain all existing **N/H/C/E** control-kind marks and native widgets.

SDL dialog review (2026-11-15): existing **C** buttons/checks/radios support
keyboard activation. File selectors and message boxes provide explicit tab
order and initial focus; messages wrap in a scrollable editor, and dialog
sizing accounts for the display and window frame. Zero-order canvases retain
Tab for application editing. Existing control-kind marks are unchanged.

Picker keyboard review (2026-11-15): all adapters redirect a picker tab stop
to its native or composed editor. GEM **C** pickers use standard form height
outside compact hosts, caret-component Up/Down and typed Enter commit. The
**C** calendar has arrow/Enter/Escape navigation and a plain one-pixel frame;
other dialog chrome and all control-kind marks are unchanged.

Keyboard traversal review (2026-11-15): all controls inherit opt-in positive
`tab_order`; zero excludes a stop. Shared ordering calls private Win32, AppKit,
BeAPI, GTK, Xt, XView and WINGs focus operations, or the existing SDL/GEM focus
state. Native editors intercept traversal before their widget defaults.
Single-line Enter-as-Tab defaults to true. Existing **N/H/C/E** classifications
are unchanged: this adds navigation policy without replacing native widgets.


GEM form input review (2026-11-15): the existing **C** check/radio/button
controls handle Space activation (buttons also accept Enter), without repeat
activation while held. The **C** combo routes popup commands before its
private editor: F4 or Alt+Down opens, arrows move the highlight, Enter commits,
and Escape dismisses. Tab dismisses the popup and traverses. Focus transfer
repaints the shared GEM surface so the previous caret/ring disappears,
including last-to-first wraparound. No control-kind marks change.

GEM form sizing/selection review (2026-11-15): **C** editable-combo commits
synchronize their real private text editor before notifying the application.
Standalone form fields, date/time pickers and default buttons share 24 pixels; the GEM demo
uses a 32-pixel row pitch. Compact property, toolbar and settings
editors retain their existing dimensions and all control-kind marks remain.

GEM frame review (2026-11-11): window-owned status strips retain shared
**C** painting and span the normalized client width. SDK 1.5.2 provides a
single-pixel compact AES border without the old gutter, inner rule or
L-shaped grip. Native resize hit testing stays on the outer corner border.
Native also detects legacy four-pixel borders and excludes their inner
rule while preserving requested client dimensions. Native-scrollbar
windows and nested document hosts keep their existing bounds.
GEM's **C** toolbars draw their content-facing border after commands on all
four docking edges, honoring disabled border sides. Shared table
header surfaces and their final column separator honor the table's outer
border mask, avoiding a second frame on panes that meet window edges.
GEM column headings use flat backgrounds, single vertical separators and
a continuous bottom rule, including in virtual tables. Group bands omit
their top edge and retain their side and bottom edges, avoiding doubled
rules beneath column headings and between collapsed groups.

This document records how every public visual control is implemented in each
supported backend. It describes the code as it exists, not merely what the
underlying platform could provide. Its purpose is to make avoidable custom
implementations easy to find.

Audit date: 2026-12-03 (whole-library parity audit; earlier widget audits retained).

GEM document chrome review: the document-associated status-bar constructor
selects the canvas host, putting its existing **C** status painting inside
scrollbar edges. Other backends retain their existing host and kind. Toolbar
icons now use a theme primitive; GEM's **C** toolbar applies the same binary
disabled stipple as stock text so gray masks no longer disappear as white.
That review is followed by the document-scroll association: GEM document
canvases now use **N** AES frame scrollbars through the portable
`app_wnd::set_scroll_content` API. Their application painting stays custom,
so an associated GEM canvas is **H**; unassociated/nested canvases remain **C**.
AES owns track sizing, arrow/page input and thumb tracking, removing duplicate
canvas tracks and the compact-sizer gap. Other backend kinds are unchanged.

GEM combo popup routing repair (2026-11-06): selection-only and editable
combos retain their **C** classification and existing themed popup. Open
popups receive both press and release before canvas capture, button dispatch
or ordinary sibling controls. This makes hosted font/size fields usable over
a document canvas. Outside dismissal consumes the gesture. The real Rasta/AES
input test covers hosted font/size selection, change/dropdown notifications,
no pointer leakage, and fresh document input after dismissal.

Recent-feature audit: hosted-control bars use shared painted tool chrome plus
ordinary child controls. Native-button-only Win32/AppKit/Haiku bars retain
their **H** kinds. Switching between the two recreates the internal surface;
removed controls are destroyed/detached, and ruler cancellation is shared.
These repairs do not change the per-control kind marks. The parity follow-up
also preserves XView editor priority inside canvas hosts, synchronizes Athena's
initial client geometry, and fixes WINGs resource ownership through a small
SDK patch and native file-panel teardown. GTK retains native GtkPaned handles
with stable minima across orientation changes. No control is replaced with a painted
emulation to obtain matching behavior.

CPC debugger follow-up: OPEN LOOK entries now apply live display-width
changes, and choice stacks align their text with adjacent entries and buttons.
Motif keeps repaint coalescing active until queued expose delivery; WINGs
batches native notifications before refresh and omits redundant presentation
replies. These backend repairs change no native/hybrid/custom kind marks.

CPC follow-up: GEM menu activation/input routing and Motif repaint fairness
change no control kind marks. AES remains the menu implementation; the
optional GEM input extension stays inside the toolkit adapter.

Menu enabled-state review (2026-11-07): all existing kind marks remain. Native
menus use their toolkit's insensitive state; SDL2 and Window Maker dim painted rows.

Menu check-state review (2026-11-03): all existing kind marks remain.
Checkable commands retain portable state and update native marks silently.
GTK/Granite uses boolean GActions, Motif uses native toggle menu items,
Athena supplies SmeBSB left bitmaps, and XView uses toggle menus for groups
containing options (ordinary commands remain momentary). Win32, AppKit,
Haiku and AES use their native checked/marked states. SDL2 and Window Maker
retain their existing popup renderers and reserve a tick gutter.

GEM follow-up (2026-10-23): SDK file/folder selectors and standard alerts
are restored as **N** controls. Existing painted controls remain **C** for
the reasons in the reviewed-proposals table. Disabled gray stock text uses
checkerboard ink on the monochrome display. Embedded combo/date/time editors
preserve the shared enclosure; time uses square buttons and the editor's
actual caret/selection. AES activation clicks follow normal client dispatch
once, and returning from a custom splitter cursor invalidates the SDK's
stale system-form cache. Navigation retains a small inner inset and equal
six-pixel outer margins/search separation. Property rules stop at the last row.

Athena input review (2026-10-23): existing **N/H** kinds are retained.
Single-line AsciiText fields use the sink's actual line height and final
border-adjusted interior, keeping glyphs visible. Combo menus use SmeBSB's
native left-bitmap checkmark for the current exact match, independently of
pointer hover. Settings search is an AsciiText editor with a native Label
prompt; search and framed navigation have equal six-pixel outside spacing.
Date fields retain the standard editable-combo/calendar composition; time
uses equal Command halves and preserves the selected component while stepping.
Native-owned Form hosts accept smaller geometry proposals rather than
reporting the previous allocation as their preferred size. Header surfaces
include a bottom rule separating a group band from its first data row.

Motif control review (2026-10-23): date fields remain **H**, using the genuine
XmComboBox enclosure, text field and arrow with calendar posting substituted
for list posting. Custom property dropdowns use the same native selection-only
combo and inherit the containing editor's border policy. Time fields remain
**H**: an XmForm encloses the native text field and two equal square
XmArrowButtons, with colors and relief taken from a standard combo. Selected
text components and caret position survive repeated increments. Calendar
pointer capture dismisses on an outside click and releases when the popup
closes. Property text, boolean and dropdown values share black ink and the control
font, with matching light entry backgrounds.
Native check labels align left, and theme check probes use the same control
font, indicator preference, unselected fill and relief as real toggles.
Settings trees retain native scrolling with eight-pixel indentation; labeled
search and navigation share six-pixel outer margins and a six-pixel gap.

Motif disclosure review (2026-10-23): accordion headers and table grouping
bands share the native tree's flat triangle geometry and Xlib fill routine.
All three use black arrows, including selected headers, rather than inheriting
selection-text colors. Existing native/hybrid kind marks are unchanged.

The Window Maker/Motif/GEM review uses joined editable-combo fields for
dates (`DD.MM.YYYY`) and times (`HH:MM[:SS]`). Window Maker and Motif are
**H** compositions of native text/buttons and shared civil-date policy;
GEM remains **C** using its existing themed editor and calendar buttons.
Window Maker navigation uses a native WMList and WMTextField. Its row-drawing
hook adds optional icons and bold black section labels while WINGs owns
selection, scrolling and the enclosing border. Fixed sections have no
collapse buttons; page rows use compact indentation. Search and navigation
have matching six-pixel outer margins and gap.
Search uses a native text editor and
`Search:` prompt on these three backends. GEM standard panels and messages are **N**: SDK `fsel_exinput`, `fsel_save`,
`fsel_directory` and `form_alert` own their controls, layout, editing and
synchronous interaction. Their placement follows the SDK; these entry
points have no owner-position argument.
The pinned SDK and published runtime image remain unchanged.

The OPEN LOOK control review retains native **H** navigation, choices and
pickers. Search is a labeled Panel text item; section rows use native bold
fonts and inactive styling. List sizing reserves the native scrollbar and
fits whole rows using its actual metrics. Date/time fields extend the native editable
combo, with a native Panel-button calendar or paired image buttons. Native
windowless items are excluded from portable background copies, and queued
repaints merge their damage rectangles rather than clearing editors.
On Linux, the image-button adapter releases the old label string when
switching a native button to a server image. The SDK's Linux
[`panel_make_image`](https://sources.debian.org/src/xview/3.2p1.4-28.1/lib/libxview/panel/p_utl.c/)
path frees that string only for string replacements, so an image replacement
otherwise loses the allocation. The non-Linux toolkit path retains its own
normal ownership.



The SDL2 control review retains **C** controls: SDL has no native widget kit.
Editable combos embed the existing text editor; date and time fields extend
that composition. Framed navigation/search use equal margins and compact
indentation, with a drawn search magnifier. Theme lists retain the same inner
selection margin as real lists. Table modifier routing, tab-child hit testing,
completion mouse/keyboard handling and renderer-owned bounded text caching
are covered by the SDL control fixture.

SDL2 spacing review (2026-10-23): the **C** kinds remain unchanged. The
fallback search row reserves its resolved input height, keeping its gap to
the framed navigator equal to the six-pixel outside margins. Picker fields
fit their formatted text within the supplied allocation, growing for visible
seconds. Time replaces the combo indicator through its drawing override;
its two square buttons use matching mirrored arrow masks. Editing, drawing
and mouse hits share the narrow button-column geometry.


The GTK4/X11 control review retains native composition (**H**) for GTK
pickers and Athena settings/pickers. Generic GTK uses linked native entry
and menu-button fields. Athena uses native text, Label, Toggle and Command
widgets for navigation, calendar days and time steps. File/folder dialogs
now consistently use the native Xaw browser (**H**), with server-enforced
modal input. Window image presentation uses ordered monochrome dithering;
source image data remains unchanged. Verification is recorded in the feature
matrix; elementary was not retested during this review.

The Windows/elementary control review retains the existing kind marks.
Windows accordion headers omit the extra focused-header outline; native
DATETIMEPICK_CLASS fields include literal text padding. GTK editable combos
retain their native caret during model synchronization. Painted tables consume
press/release once and share paint/hit-test metrics. GtkPaned retains native
handle painting with explicit allocation and deferred portable ratio delivery;
GtkNotebook retains native themed tabs with padded labels. Property-grid right
frames use a separate shared canvas outside the scrollbar's painting region.
Partial GTK button frames use scoped native CSS on the original GtkButton;
restoring all edges removes the override, and all sixteen masks are checked.


Menu audit, 2026-11-10: GEM remains **N** (AES object-tree menu). Installation
failures are reported, and rejected switches retain the preceding menu owner;
no application menu painting or item filtering is introduced.

## Settings navigation and civil pickers — 2026-10-21

These rows extend the per-backend inventory below. **H** means native
widgets are composed with shared page lifecycle or availability policy;
no custom painting replaces those widgets.

| Backend | `settings_sidebar` | `date_picker` | `time_picker` |
| --- | --- | --- | --- |
| elementary | **H** GraniteSettingsSidebar/SettingsPage metadata and GtkStack, with borrowed Native pages | **N** GraniteDatePicker | **H** GraniteTimePicker, optional GtkSpinButton seconds |
| GTK Wayland | **H** GtkListBox-backed native tree rows | **H** linked native GtkEntry/MenuButton with GtkCalendar popover | **H** linked native GtkEntry/MenuButton with GtkSpinButton popup |
| Windows | **H** genuine WinUI NavigationView in DesktopWindowXamlSource, with native search and ImageIcon rows | **N** DATETIMEPICK_CLASS | **N** DATETIMEPICK_CLASS time mode |
| macOS | **H** AppKit source-list NSOutlineView, sidebar material and optional NSSearchField | **H** NSDatePicker and internal calendar action inside one native text-field bezel | **H** NSDatePicker time elements inside one native text-field bezel |
| Haiku | **H** framed BOutlineListView with equal panel margins, automatic scrollbar visibility and optional search | **H** DateEdit with an internal calendar button and native BCalendarView popup | **H** BPrivate::TimeEdit with corrected field metrics and native arrows |
| OpenMotif | **H** XmContainer tree and labeled XmTextField search | **H** genuine XmComboBox field/arrow with XmPushButton calendar | **H** joined XmTextField with paired owned XmArrowButtons |
| X11/Athena | **H** labeled AsciiText search and framed native Label/Toggle rows, equal outer spacing, disabled stipple and full-width selection | **H** existing AsciiText/MenuButton field with native Toggle day grid and Command month buttons | **H** existing editable field with two native Command arrow buttons |
| OPEN LOOK | **H** native PANEL_LIST with indented items, bold inactive sections and labeled search | **H** native editable-combo field with Panel-button calendar | **H** native editable-combo field with paired native image buttons |
| Window Maker | **H** native WMList with icon/section row drawing, fixed groups, compact indentation and labeled WMTextField search | **H** joined WMTextField/combo arrow and WMButton calendar | **H** joined WMTextField with paired WINGs-relief arrows |
| SDL2 | **C** framed themed tree and search editor | **C** existing editable combo with a themed calendar popup | **C** existing editable combo with paired step arrows |
| GEMix (direct and gemd) | **C** compact themed tree and labeled search | **C** editable combo with calendar popup | **C** joined colon editor and paired arrows |

Granite settings rows use the installed theme's `sidebar` CSS class for
padding, background, border and selection. A missing icon/title grid gap in
Granite 7 is restored to six logical pixels; existing native spacing is kept.
No replacement row painter or application CSS palette is introduced. The
**H** classification is unchanged.

Windows settings navigation uses the actual WinUI 3 NavigationView hosted
by DesktopWindowXamlSource, including native AutoSuggestBox search and
ImageIcon rows. Its private peer owns the island and disconnects callbacks
before parent teardown. The Docker SDK pins Windows App SDK 1.8 metadata;
the Windows VM supplies the matching installed runtime.

Mac settings navigation uses a native source list, sidebar material and optional
NSSearchField. Other backends compose their existing text editor for optional
search. Stock Mac toolbars use flexible-height native flat buttons and separators; their
arbitrary edge/multiple-bar contract does not match titlebar-owned NSToolbar.
Rounded stock buttons retain AppKit painting under partial edge masks, and
borderless read-only text is transparent on its containing page. Workspace
icons resolve native CGImages into premultiplied Quartz buffers before
straight-RGBA publication, with the existing fallback for an empty render.
Content views/window delegates check weak resource-generation tokens before
late callbacks; retained-view tests cover resource recreation and C++ deletion.
These compositions keep native widgets and peer-owned state; no replacement
control painter or process-wide state map is introduced.

Mac rounded-button edge masks use the intrinsic native control height and
AppKit alignment rectangle rather than trimming the outer view margin.
The same clip applies to native painting and layer composition, so disabling
an edge removes the inset bezel while retaining AppKit's rounded drawing.

GTK Wayland's existing **H** tree/settings adapters now include native
GtkImage children for optional images, with owned texture pixels and the
configured logical icon size. GTK/elementary structural hosts retain their
native **H** composition; the fixed child overlay is clipped and non-measured
to avoid turning the current client height into a new top-level minimum.

Granite's real settings widget is preferred over emulation. Athena uses native
Label/Toggle rows with insensitive headings and full-row selection. XView
and WINGs use their native text lists because their existing trees are
library-painted; XView retains optional descriptor images without displaying them; WINGs
paints optional page icons through WMList's supported row callback.
Other native trees display images. Haiku uses its SDK's shared-kit editors
and links `libshared`/`localestub`, following the existing private-kit tree
adapter pattern. Native date availability is enforced at commit; GTK calendars
also mark unavailable days and apply native insensitive day-label states. No universal gray-day rendering is claimed.
The SDL/GEM **C** justification is recorded in the reviewed-proposals table.
Haiku's existing tree **H** classification is unchanged: rebuilding suppresses
obsolete native-row paint/latch callbacks until the new model is installed.

Motif tree repaint review: expand/collapse and selection invalidations target
the retained inner `XmContainer`. The border is a separate native `XmFrame`
around a shadowless automatic `XmScrolledWindow`, isolating it from Motif's
whole-scroller clears on outline size changes. Explicit border changes update
the frame shadow. The **N/H** tree classification is unchanged.

Motif repaint review: collection and split-view kind marks are unchanged.
Peer-owned pending exposes merge repeated invalidations without clearing the
visible frame. Accordion refresh schedules one invalidation; shared split
refresh avoids unchanged pane bounds and repeated shows of visible panes.

Motif window geometry review: native shell/main-window/menu hosts retain
their existing kind marks. Shell sizing reserves the negotiated menu area
so the requested work area remains available to bottom-aligned controls.

Shared shader lifecycle review: 2026-10-08. Resource creation and
source-less installation retain pending status until an output
succeeds. This state correction preserves the shader-view kind marks.

The Haiku/Windows/elementary control review retains native controls while
correcting composition: Haiku and Windows stock edge toolbars are **H**,
with native toolbar controls owning buttons and separators. Explicit derived
bars retain their existing **C** drawing contract. Haiku list controls and
primitives share BControlLook scroll-view frames; accordion headers use the
same surface/disclosure parts as table groups without an extra separator.
Property grids remain **H** (or **C** on SDL/GEM), with value editors parented
to their background canvas, native-sized editors,
matching host backgrounds and a light dotted grid across labels and values.
Win32 partial button borders clip the native control instead of switching to
a different renderer. GTK partial button masks use scoped CSS on the original widget.
Granite navigation icons use centered native GtkImage widgets at 24 logical
pixels. Search uses GtkSearchEntry on GTK, and native text editors with a
small magnifier on Windows/Haiku; its width matches the navigation column.

## X11 hosted-control teardown — 2026-11-07

`canvas` destroys its children before its widget, as X11 shells and the OPEN LOOK
and Wayland hosts already do. Outside an Xt dispatch `XtDestroyWidget` frees a
tree at once, so hiding a toolbar with a hosted combo box crashed in the child's
own destruction. `native_ruler_toolbar_tests` reproduces it.

## Input and footer consistency — 2026-10-22

Control kinds remain unchanged. Shared geometry resolves single-line entries,
both combo styles and date/time pickers to one active-theme input height.
SDL2/GEMix retain **C** text renderers because neither supplies a standard
entry widget; their line metrics now center single-line text. Athena text-sink
margins, native font/client metrics on Win32, and AppKit alignment rectangles
preserve native painting and interaction on the other adapters.

OPEN LOOK retains its **N/H** native input items. After a canvas copy, the
adapter preserves windowless Panel item rectangles during background copies so their text and controls
remain visible above their parent's background. Items whose callback binding
has been removed are skipped during XView's deferred native destruction.

Haiku combos and the date calendar trigger share native BControlLook menu-field
surfaces and the public native arrow painter. All three dropdown indicators
share that arrow. The **H** DateEdit keeps its compact preferred width inside
the allocation. Date separators use measured glyph widths rather than fixed
spacer cells. Date and editable-combo triggers use narrow hit areas with centered
native arrows on document paper, leaving one text-field frame. Native pressed
backgrounds remain visible while a popup is open. A second trigger click
closes it, and stale close notifications cannot clear a newer popup's state.
The native calendar
opens immediately below the field, at least as wide as the field and wider
when needed for seven readable day columns. Equal square native month buttons
use the standard text-control height. The existing **H** search editor draws
the native text-field frame,
matching the navigator viewport. The **C** status footer remains necessary
because BStatusBar is a progress indicator; its flat panel fill and single top
rule avoid a recessed appearance. All backends reserve status bars below
bottom toolbars independently of attachment order.

Haiku's **H** table keeps native rows and Shift anchors when grid/stripe flags
change. Native selection echoes no longer clear and rebuild an unchanged
selection, preserving ordinary click-to-replace after a multiple selection.

## Legend

| Mark | Meaning |
| --- | --- |
| **N** | A platform/toolkit control owns the control's presentation and main interaction. Portable code adapts its data and events. |
| **H** | Hybrid: native widgets provide the host, scrolling, or part of the interaction, while library code composes or paints a material part. |
| **C** | Library-painted or library-operated control; the platform supplies only a generic window/drawing surface. |
| **E** | External desktop helper, with a library fallback where documented. |

`list_box` is a compatibility alias of `list`, not a second implementation.
Models, layouts, graphics, fonts, clipboard, screen discovery, and signals are
services rather than controls and are outside this control inventory.
The inherited `wnd` mouse-cursor adapter, including its resize shapes and the
documented GEMix/macOS precision-pointer fallbacks, is likewise common window
behavior; adding its system cursor mapping does not change a control's **N**,
**H**, or **C** classification below.

## Applied native replacements

| Backend and control | Result | Portable behavior retained in C++ |
| --- | --- | --- |
| Windows `status_bar` | **N/H**, `STATUSCLASSNAME` with `SB_SETPARTS` and `SB_SETTEXT` | Text, part ordering, fixed/flexible widths, visibility, edge reservation, and fallback for an unsupported part count. The common control owns drawing and the size grip; derived bars retain the painted path so drawing overrides still work. |
| Athena `split_view` | **N/H**, Xaw `Paned` | Native pane constraints commit live full-separator dragging; XOR grips are disabled. Portable ratio, minimums and borrowed lifetimes are retained. |
| Athena collection/table/canvas scrolling | **H**, stock Xaw `Scrollbar` children | Portable content, row ranges and chrome reservations; peer-owned adapters preserve endpoints while Athena owns the stippled thumb and pointer behavior. |
| Motif `tree_view` | **N/H**, `XmContainer` outline in both presentation modes | Stable IDs, hierarchy data, icon ownership, and signals. Presentation mode now changes gadget relief instead of changing to a painted `XmDrawingArea`. |
| Motif `icon_view` | **N/H**, spatial `XmContainer` with `XmIconGadget` entries | Item model, stable selection index, images, label mode, disabled state, activation, and scroll offset. The collection is materialized, which matches `icon_view`'s owned-vector contract. |
| macOS stock controls | **N/H**, AppKit button drawing and native text/image table, outline and collection cells | Portable models, native actions, validation and derived-control drawing hooks. Stock accordions use a native scrolling disclosure stack without a duplicate painted stack. |

## Reviewed proposals deliberately retained

| Backend and control | Decision |
| --- | --- |
| SDL2 `settings_sidebar`, `date_picker`, `time_picker` | Keep **C**. SDL supplies no desktop widgets. Navigation reuses the existing framed tree/search editor; pickers extend the editable combo with one themed calendar or paired time arrows, sharing input, height, paper and availability policy. |
| GEMix `settings_sidebar`, `date_picker`, `time_picker` | Keep **C** through the existing themed tree and entry/choice controls; AES supplies no matching settings or date/time widget. |
| All backends `tab_strip` | Keep **C**. No toolkit offers tabs that own no pages and dock on a non-client edge of an arbitrary host; `tab_view` remains the native page-owning control. Added 2026-11-07 for Isaac's sheet tabs. |
| All backends `password_edit` | Keep **C**. Masking is not universal: Athena's `AsciiText` can only hide all echo, Motif's `XmTextField` needs modify-verify callbacks and SDL2 has no field. One painted canvas gives every backend the same behavior through the text path they already route. Added 2026-11-07 for Blaise's account passwords. |
| Wayland/elementary `toolbar`, `ruler`, `status_bar` | Keep **C**. These are arbitrary-edge portable non-client strips with staged application painting. GTK 4 has no ruler or multipart in-client status-bar control, and removed the GTK 3 toolbar widget. Native editors are used inside the property grid. |
| Wayland/elementary advanced source/table drawing | Keep **H**. Stock content uses GtkSourceView/GtkColumnView; application lexer overlays, markers, diagnostics, derived drawing and grouped/headerless/alternating tables retain the shared semantic painter because GTK widgets do not implement those portable staged hooks. |
| Wayland/elementary `shader_view` | Keep **C**. GTK drawing areas host application-owned multipass/history image programs; no Granite widget provides that program contract. |
| Haiku `status_bar` | Keep **C**. `BStatusBar` is a progress indicator, not a window footer. |
| Window Maker `ruler` | Keep **C**. `WMRuler` represents `WMText` margin and tab-stop state, not a generic measuring strip. |
| macOS `ruler` | Keep **C** for the public control. `NSRulerView` requires an `NSScrollView` client, while the portable ruler attaches to any `wnd`. A future text-editor-specific ruler can use it. |
| OPEN LOOK/XView `split_view` | Keep **H**. `OPENWIN_SPLIT` creates another view of one `CANVAS`/`TEXTSW`; it cannot host two arbitrary borrowed controls. |
| OPEN LOOK/XView `status_bar` | Keep **C**. Frame footers live outside and resize the content panel, while `non_client` reserves an in-host edge; combining both would reserve the strip twice. OLIT `FooterPanel` is not linked by this XView backend. |
| Motif `status_bar` | Keep **C**. `XmNmessageWindow` likewise participates in `XmMainWindow` geometry and only directly represents one message, not the portable in-host multi-part strip. |
| Motif `table_view` | Keep **H**: one buffered Motif-themed table viewport with native `XmScrollBar` peers. `XmContainer` detail view cannot provide virtual rows, grid lines, or matching portable column sizing; using it only for materialized data produced incompatible tables and rebuild flicker. Native tree and icon controls retain `XmContainer`. |
| Window Maker `main_menu` | Keep **H**. The linked headers expose `WMMenuItem` through `WMPopUpButton`, but no public `WMCreateMenu`/show-at-point API with submenu support. The existing click-persistent popup preserves the menu contract. |
| Haiku buttons/checks/radios | Keep **H**. Native controls own focus and interaction; owner/custom drawing is an explicit theme policy rather than a missed control. |
| macOS derived controls | Keep staged rendering for explicitly derived controls. Stock rounded buttons retain native painting under partial edge masks. Default stock buttons, checks, radios, tables, trees, icons and accordions use AppKit painting. |
| macOS `code_edit` and `status_bar` | Keep **C**. `NSTextView` alone does not implement the portable source editor's document, folding, gutter, marker and completion contract. AppKit has no stock window footer matching the in-client multipart status strip. |
| Windows derived controls | Keep the subclass drawing path to preserve protected overrides. Exact stock controls with default borders retain native painting, as with `status_bar`. Partial button/status frames use the staged path. |
| Haiku `icon_view` | Keep **C**. Haiku's icon-grid implementation, `BPoseView`, is Tracker-private rather than a reusable public application control; a painted `BView` uses portable scrolling with `BControlLook` scrollbar parts and the system thumb preference. |
| SDL2 file open/save/directory | Keep **C**. SDL2 has no file-panel or desktop-widget API; one themed library browser can still provide consistent modal ownership, special-folder navigation, native-or-generic file icons, and standard-filesystem behavior without an external process. |
| X11/Athena `tab_view` | Keep **C**. Athena has no notebook or tab widget, and `Paned` only divides arbitrary children; painted tab chrome around borrowed page windows is the closest faithful implementation. |
| All accordions | Keep their current implementation and shared table-group header parts. Paned/split widgets do not implement disclosure-stack semantics. |
| Non-Athena `canvas` scrollbars | Keep their existing themed implementation, now drawing the complete classic bar — both arrow buttons, the trough, and the thumb — from the shared `classic_scrollbar` split. The portable signed 32-bit content contract requires exact endpoints and shared ruler/corner geometry. Athena now adapts actual Xaw scrollbar fractions to that contract without changing other backends. |
| Toolbars without a native adapter and explicitly derived bars | Keep **C**: a shared menu-themed canvas preserves arbitrary edge attachment, multiple stacked strips, independent toggles and named exclusive groups. Native menu theme primitives provide its appearance. |
| Custom property dropdown cell | Keep **C** within the inspector: native string-list combos cannot host arbitrary controls or provide application-defined value converters. The popup content itself retains its control’s native or canvas implementation. |
| GEM/SDL `property_grid` | Keep **C**: these backends have no stock property inspector; the grid reuses their existing text/check/combo controls and canvas scrolling. Other backends are **H**, combining native editors with shared labels and row geometry. |
| Win32 `property_grid` | Keep **H**: Microsoft’s PropertyGrid implementations belong to MFC or WinForms, which are not dependencies of this Win32/MinGW library. Native EDIT, checkbox and combo controls remain the value editors; the portable grid supplies uniform row geometry and light dotted separators. |
| All `shader_view` controls | Keep **C**: no stock widget executes Native's bounded programmable image profile. Reusing the existing canvas host retains native hierarchy/input/composition without replacing standard controls. |
| All `canvas` hosts | Keep **H**. The backend supplies a real child drawing surface and its event routing; application painting owns the client pixels, while backend or portable code supplies chrome. |

There is no stock general-purpose Win32 splitter, accordion, code editor, or
ruler equivalent to the portable contracts. SDL2 and GEM/AES likewise do not
provide a complete reusable child-widget set, so custom controls are expected
in those backends.

## Linux X11/Athena

The 2026-09-07 custom-dropdown audit retains the control kinds below. An Xt
input pipe wakes the normal application loop for posted work, so native-button
and custom-canvas commits complete after input dispatch. The inspector
regression uses that production path without a test timer draining the queue.

The 2026-09-05 follow-up retains Athena controls, specializing Form geometry
only for Native-owned containers. Child preferences cannot shrink these hosts
or unmap them during layout. Native child borders fit inside assigned bounds.
Buffered collections preserve visible pixels until the next copy and coalesce
Exposes. Pre-show graphics support theme lookup during creation. Six X11
CTests cover these changes, including pixels, resize and separator dragging.
Seven SDL2 CTests also pass after the shared pressed-tab text-color correction.
The X11 follow-up adds private splitter pane hosts (not application panels),
server-delivered pointer tests, full-width bordered combo menus with native
text synchronization and pointer-hover highlighting. Menu titles and popups
have individual borders with no additional full-width bar rule. Native message
button rows are centered; alert shells open over the current parent position,
or screen center for a hidden owner, with screen-clamped placement.
Stock Xaw scrollbars serve tables, icon grids,
trees and canvases, and the live splitter has a small non-XOR grip. Visual
checks run in monochrome TWM inside Xephyr with display-local resources.
Selected tabs are white
and open to the page without a separator. Window images use ordered black/white
dithering, including canvas images, while source RGBA image buffers stay intact.
Code text also follows the monochrome desktop presentation.
Accordion headers have top rules, and alternating table rows retain the white
content background. Native alerts use local copies of GEM's monochrome assets
in `toolkits/x11/alert_icons.cpp`, not a dependency on the GEM backend.

| Public control | Kind | Current implementation |
| --- | --- | --- |
| `app_wnd`, `modeless_wnd`, `modal_wnd` | **N/H** | Xt top-level/transient shells; portable ownership and modal-result state wrap Xt grabs and window-manager protocols. |
| `wnd` | **H** | Xaw `Form` child host with library paint/input routing. |
| `main_menu` | **N/H** | Xaw `MenuButton`, `SimpleMenu`, `SmeBSB`, and `SmeLine`; a composed Xaw menu bar maps mnemonics and shortcuts; left bitmaps show checked options. |
| `button` | **N** | Xaw `Command`. |
| `check` | **N** | Xaw `Toggle`. |
| `radio` | **N** | Xaw `Toggle` with radio grouping. |
| `list` | **N** | Xaw `List`; column width follows the viewport for full-row selection. |
| `combo_box` | **H** | Xaw `AsciiText` plus `MenuButton`/`SimpleMenu`; Athena has no single combo widget. The current exact match carries a native SmeBSB checkmark. Children fit synchronously before/after mapping; text is centred from the real sink line height and symmetric Xaw margins; the backend also sets Text's effective top margin, which libXaw 1.0.16 `SetValues` leaves stale (2026-10-18). |
| `text_edit` | **N/H** | Xaw `AsciiText`; portable validation and clipboard policy wrap the native editor. |
| `accordion` | **C** | Library-painted collection in an Xaw host. |
| `tab_view` | **C** | Library-painted tabs, framed/strip-only page chrome, and borrowed-page routing in an Xaw host. |
| `icon_view` | **H** | Library-painted wrapping grid with a native Xaw scrollbar, including inside accordions. |
| `tree_view` | **H** | Library-painted hierarchy with native Xaw scrolling; Athena has no outline widget. |
| `table_view` | **H** | Model-backed virtual table painter with native horizontal/vertical Xaw scrollbars. |
| `code_edit` | **C** | Portable document/editor painted in an Xaw host. |
| `split_view` | **N/H** | Xaw `Paned` with private Form pane hosts preserving child borders; captured full-strip dragging through native constraints, without XOR grips. |
| `panel` | **N/H** | Athena Form subclass; native hosting/background with portable geometry ownership. |
| `property_grid` | **H** | Compact typed rows with separate labels/scrollbar and a canvas value host parenting native text/check/combo editors; plain values use black text, custom dropdowns retain the native choice-combo enclosure, and background painting cannot cover editor input. |
| `toolbar` | **C** | Menu-themed canvas strip at any edge; momentary/toggle/exclusive tools and configurable image sizes. |
| `canvas` | **H** | Xaw `Form` drawable host with portable client/ruler painting and actual Xaw scrollbar children. |
| `shader_view` | **C** | Existing canvas host with the shared image-shader executors, owned source, ordered passes and temporal history; optional GLSL follows live capabilities. |
| `ruler` | **C** | Shared library-painted non-client strip. |
| `status_bar` | **C** | Shared library-painted non-client strip. |
| File open/save/directory | **H** | Owner-centered native Xaw file browser, with transient hints and native pointer/keyboard grabs. |
| `message_box` | **N/H** | Xaw `Dialog` shell and Xaw buttons, composed to support the portable one-to-three-button contract. |
## Linux SDL2

The 2026-10-06 directional-tab audit retains **C**: SDL2 has no tab widget.
Structural painting disables the old renderer clip before changing a child
viewport, preserving right-side strips on accelerated renderers. Neighboring
tab hosts with rulers and a status bar pass the four-edge pixel regression
with both software and desktop rendering; the input-chrome gallery is also
visually checked.

The 2026-09-06 lifecycle audit adds application `request_close()` policy
dispatch for title-bar close and quit, preserving the event loop while a
save decision is pending. The native/hybrid classification is unchanged.
The same audit combines every structural host in parent-depth paint order
and preserves canvas mouse-button identity and gesture capture through
tab/split nesting. Software-renderer selection bypasses GPU probing, and
the event loop releases the complete SDL runtime after final window close.

| Public control | Kind | Current implementation |
| --- | --- | --- |
| `app_wnd`, `modeless_wnd`, `modal_wnd` | **N/H** | `SDL_Window`; portable ownership, close-request policy, modality filtering, positioning, first-frame presentation, focus-click-through with one-shot activation-release reconstruction, renderer-before-window teardown, and results. |
| `wnd` and all child-control hosts | **C** | SDL event routing and renderer-backed library windows; SDL2 supplies no desktop widget set. |
| `main_menu` | **C** | Library-painted menu bar and popup with SDL keyboard/pointer dispatch and a tick gutter. |
| `button`, `check`, `radio` | **C** | Library-painted controls using SDL's neutral system-gray emulation palette; live and complete theme check/radio drawing share the same stages and geometry. |
| `list`, `combo_box`, `text_edit` | **C** | Library layout, painting, selection, editing, and conventionally stacked popup behavior; text selection uses the same active/inactive foreground and background palette as collections, and bounds changes reclamp retained text scrolling. Either combo field region opens the popup, its hot row follows pointer motion, it receives hits ahead of covered siblings, and it commits a row on the first press. Combos use a content-colored inset arrow button, and SDL text-input and clipboard services are used. |
| `accordion`, `tab_view` | **C** | Library-painted headers/tabs, including stable optional accordion frames, framed/strip-only tab pages, frame-aligned tab-strip starts, one-pixel selected-page overlap on every edge, and page routing. |
| `icon_view`, `tree_view`, `table_view` | **C** | Shared library collection painting, root-relative hit testing, and scrolling; collection scrollbars share classic arrow/trough/thumb painting and SDL thumb capture, tree frames are optional and default on, and SDL uses compact disclosure arrows without connector lines. Tables finish with complete rows and their complete outer frame. |
| `code_edit` | **C** | Portable document/editor and library painting. |
| `split_view` | **C** | Library pane geometry, registered root-relative divider hit testing, pointer-captured drag handling, and resize cursor. |
| `panel`, `canvas` | **C** | Nested regions of the emulated-control tree; all structural hosts paint in parent-depth order with local SDL viewport clipping. Canvas routing preserves left/middle/right identity and captures motion/release for the pressed surface through tab and splitter nesting. |
| `shader_view` | **C** | Existing canvas host with the shared image-shader executors, owned source, ordered passes and temporal history; optional GLSL follows live capabilities. |
| `property_grid` | **C** | Compact typed rows reusing the backend text/check/combo editors and canvas scrolling. |
| `toolbar` | **C** | Menu-themed strips on any edge with momentary/toggle/exclusive tools and 16/24/32px images. |
| `ruler`, `status_bar` | **C** | Shared library-painted non-client strips; status parts use gray chrome surfaces and highlighted/shadowed edges. |
| File open/save/directory | **C** | One compact resizable themed browser for all three modes, with icon-backed Places and Name/Type/Size tables, icon-only history navigation, a breadcrumb/direct-address area toggled by double click, continuous draggable scrolling without pagination, separate filename entry, filters, validation, and save overwrite handling. |
| `message_box` | **C** | Library-owned themed `modal_wnd` with attributed embedded PNG semantic badges, stock control font, real Native buttons, and SDL event routing. |

## Linux OpenMotif

The CDE follow-up retains native icon gadgets with complete scaled images
and private label metrics raised by two pixels. Accordion disclosures use
the same flat triangle and raised frame as the tree's native disclosure
buttons. Both table modes have visible foreground-derived alternating
paper and light grid lines on dark backgrounds. Notebook pages attach on
all four edges from their first selection. Modal shells use CDE's dialog
palette, including white text; rulers and their corner use native menu-bar
paper and menu-foreground marks.

The 2026-09-07 border follow-up retains these control kinds. Motif edge masks
cover the focus margin before native relief, including the extra reservation
and enhancement pixels used by default buttons. Property-grid checkbox clicks
remove and restore each preview edge across all sixteen combinations; pixel
tests also vary the native focus and default-button metrics.

Shells, notebooks, split hosts and panels destroy portable children before
Xt recursively frees their widget trees. Native icon/tree pixmaps are thus
detached while their gadgets remain valid. Owned shells use Xt's own deferred
destruction, not a timeout that could outlive their parent.

| Public control | Kind | Current implementation |
| --- | --- | --- |
| `app_wnd`, `modeless_wnd`, `modal_wnd` | **N/H** | Xt shells with `XmMainWindow`; explicit keyboard focus keeps typing with the clicked editor. Portable ownership/result state wraps Motif modality; drawing-area geometry is not enlarged by theme probe children. |
| `wnd` | **H** | `XmDrawingArea` child host with library paint/input routing. |
| `main_menu` | **N** | `XmMenuBar`, `XmPulldownMenu`, `XmCascadeButton`, `XmPushButton`, checkable `XmToggleButton`, and `XmSeparator`. |
| `button` | **N** | `XmPushButton`; per-edge masks include its focus margin and optional default-button enclosure so hiding an edge removes the complete native relief. |
| `check`, `radio` | **N** | `XmToggleButton`; portable code manages radio grouping. |
| `list` | **N** | `XmList` in `XmScrolledWindow`. |
| `combo_box` | **N** | `XmDropDownList` or editable `XmComboBox`. |
| `text_edit` | **N/H** | `XmTextField` or `XmText`; portable validation and clipboard policy wrap it. |
| `accordion` | **C** | Library-painted collection in `XmDrawingArea`. |
| `tab_view` | **N/H** | `XmNotebook`; side-tab labels are rotated, page hosts use Motif forms, and strip-only mode uses `XmSeparatorGadget`. |
| `icon_view` | **N/H** | Spatial `XmContainer` and `XmIconGadget` entries in `XmScrolledWindow`; portable code materializes the owned item vector and images. |
| `tree_view` | **N/H** | Both visual modes use `XmContainer` outline and `XmIconGadget` with centered image/label alignment in a shadowless `XmScrolledWindow`; a separate native `XmFrame` keeps the border outside scrolling clears. The mode changes native gadget relief rather than selecting a custom painter. |
| `table_view` | **H** | Both data modes use the same buffered Motif-themed viewport and native `XmScrollBar` peers, with matching columns, colors, grouping, grids and scrolling. |
| `code_edit` | **C** | Portable editor painted in `XmDrawingArea`, with native scrollbars. |
| `split_view` | **N/H** | `XmPanedWindow` with a centered native sash and resizable panes. Sash and full-divider pointer dragging share the portable ratio transaction. |
| `panel` | **N** | `XmForm` child with `XmRESIZE_NONE`; Motif fills it and it is a real Xt parent. |
| `property_grid` | **H** | Compact typed rows with separate labels/scrollbar and a canvas value host parenting native text/check/combo editors; plain values use black text, custom dropdowns retain the native choice-combo enclosure, and background painting cannot cover editor input. |
| `toolbar` | **C** | Menu-themed canvas strip at any edge; momentary/toggle/exclusive tools and configurable image sizes. |
| `canvas` | **H** | Shared Motif `XmDrawingArea` collection host; the client, rulers, and themed scrollbars are painted by portable code. |
| `shader_view` | **C** | Existing canvas host with the shared image-shader executors, owned source, ordered passes and temporal history; optional GLSL follows live capabilities. |
| `ruler`, `status_bar` | **C** | Shared library-painted non-client strips using Motif theme resources. |
| File open/save/directory | **N/H** | `XmFileSelectionDialog`; portable code adapts save confirmation and directory-only behavior. |
| `message_box` | **N** | Motif error, warning, question, or information dialogs. |
## Linux OPEN LOOK/XView

The 2026-11-24 separator follow-up keeps toolbar groups as whitespace.
Popup separators are inactive, feedback-free blank XView items. The local
`native-openlook-sdk:2` patch gives them `Button_Height / 2` pixels, matching
olwm desktop separators. XView uses the same variable row geometry for
menu sizing, painting, hit testing and submenu placement. Native adds no
separator paint hook. The desktop fixture checks blank pixels, exact gap
height, pointer hits and keyboard traversal in command and checkable menus,
including reopening and repainting. Menu classification remains native.

The 2026-11-24 sheet-selector audit retains **C/H** for `tab_view`.
Selection-only tabs create only the tab-strip Panel; they have no content
Panel because their page bounds are empty. Showing, resizing, repopulating
and recreating a selector are covered by the OPEN LOOK runtime checks.

The 2026-09-05 follow-up retains native Panel items. OLGX button primitives
use the intrinsic native button height, and radio primitives use rectangular
choice-item geometry. Radio peers clear selection through `PANEL_TOGGLE_VALUE`
rather than relying on a negative ordinal. Invalidation is coalesced into the
notifier; partial exposures retain the same off-screen native primitives.
Container teardown releases children before posting dependent Panel/Frame
destruction, including the splitter's two explicitly owned nested Panels.
Deferred native callbacks lose their C++ client pointers before teardown;
new tab pages repaint after old native items have been removed. Lists fit
whole rows without clipping their lower border, and bottom tab list pages
align their real lower edge to the tab strip. Splitter grips use short raised
ribs without a box, leaving the adjoining native scrollbar unchanged.
Repeated collection resizing reuses the existing paint-window event handler;
retired native list pages hide before their deferred destruction.

| Public control | Kind | Current implementation |
| --- | --- | --- |
| `app_wnd`, `modeless_wnd`, `modal_wnd` | **N/H** | XView `Frame`/subframe and notifier; portable owner-busy and result handling. |
| `wnd` | **H** | XView panel/canvas host with OLGX-assisted library drawing. |
| `main_menu` | **N/H** | XView command/toggle `Menu`/`Menu_item` attached to `PANEL_BUTTON` items in a composed menu panel. |
| `button` | **N** | `PANEL_BUTTON`, retaining native intrinsic height and left-aligned labels while adapting width. |
| `check` | **N** | `PANEL_CHECK_BOX`. |
| `radio` | **N** | `PANEL_CHOICE` with explicit per-choice selection and portable sibling exclusion. |
| `list` | **N** | `PANEL_LIST`; live width changes reserve its native scrollbar and height uses complete native rows. |
| `combo_box` | **H** | `PANEL_TEXT` plus `PANEL_CHOICE_STACK`; XView has no single combo widget matching both public modes. |
| `text_edit` | **N/H** | `PANEL_TEXT` or `PANEL_MULTILINE_TEXT`; portable validation and clipboard policy wrap it. |
| `accordion`, `tab_view` | **C/H** | Library-painted OLGX collection/tab chrome, including framed/strip-only pages, in XView panel hosts. |
| `icon_view`, `tree_view`, `table_view` | **C/H** | Library-painted collection content with native XView `SCROLLBAR` objects. |
| `code_edit` | **C/H** | Portable editor painted in a keyboard-accepting XView Panel; key events route navigation, Shift selection, text and completion through the portable editor. |
| `split_view` | **H** | Two private XView `Panel` panes with captured live dragging, scrollbar-aware list resizing and an exposure-painted centered grip; not `OPENWIN_SPLIT`. |
| `panel` | **N** | Borderless XView `PANEL` placed on the frame at the accumulated child offset; XView clears it and it accepts Panel items. |
| `property_grid` | **H** | Compact typed rows with separate labels/scrollbar and a canvas value host parenting native text/check/combo editors; plain values use black text, custom dropdowns retain the native choice-combo enclosure, and background painting cannot cover editor input. |
| `toolbar` | **C** | Menu-themed canvas strip at any edge; momentary/toggle/exclusive tools and configurable image sizes. |
| `canvas` | **H** | Shared XView collection Panel and paint window with native XView `SCROLLBAR` objects in the reserved tracks; the client and rulers are painted by portable code. |
| `shader_view` | **C** | Existing canvas host with the shared image-shader executors, owned source, ordered passes and temporal history; optional GLSL follows live capabilities. |
| `ruler`, `status_bar` | **C** | Shared library-painted non-client strips using the OPEN LOOK theme. |
| File open/save/directory | **N/H** | XView `FILE_CHOOSER`, adapted for directory-only and save behavior. |
| `message_box` | **N** | XView `NOTICE` with one to three buttons. |
The 2026-11-29 property-grid repair keeps **H**: values remain native Panel
items. Retiring text/check/combo items hides them before deferred destruction;
combo cleanup uses the same ordered queue as its owning panel. Prompts and
values both require a complete row, including one-pixel end-of-scroll cases.

## Linux Window Maker/WINGs

| Public control | Kind | Current implementation |
| --- | --- | --- |
| `app_wnd`, `modeless_wnd`, `modal_wnd` | **N/H** | `WMWindow`/`WMPanel`; portable ownership and input gating supplement WINGs. Owned windows destroy portable children before the recursive WINGs view tree and restore owner focus and repaint after either modal or modeless close. |
| `wnd` | **H** | WINGs view/frame host with library paint/input routing. |
| `main_menu` | **H** | WINGs `WMFrame` menu titles and separator plus a library-managed Xlib popup, mnemonics, accelerators, checked-option tick gutter, and hover tracking across top-level titles while a menu is open. |
| `button` | **N** | `WMCommandButton`. |
| `check` | **N** | `WMSwitchButton`. |
| `radio` | **N** | `WMRadioButton`. |
| `list` | **N/H** | `WMList`; supported item drawing aligns selection with the collection palette. |
| `combo_box` | **H** | `WMPopUpButton` and optional `WMTextField` inside a `WMFrame`; X Shape exposes only the editable field's inset arrow while the native popup retains the complete combo width, and state-aware overlay painting keeps the disclosure glyph centered through press and release. |
| `text_edit` | **N/H** | `WMTextField` or `WMText`; portable validation and clipboard policy wrap it, including reliable whole-value selection for direct copy/paste commands. |
| `accordion`, `icon_view`, `tree_view`, `table_view` | **C/H** | Library-painted collection content in a `WMFrame`, with native `WMScroller` controls. Invalidations coalesce into a buffered paint without synchronously redisplaying the native frame. |
| `tab_view` | **N/H** | Native `WMTabView`/`WMTabViewItem` for framed top tabs; WINGs-matched directional painting and borrowed-page hosts for bottom, side, and strip-only tabs. Selected bottom/right tabs retain the same single joining line as top/left; inactive bottom/right tabs suppress their redundant inner closure and shadow their free edge. |
| `code_edit` | **C/H** | Portable editor painted in a WINGs host with native scrollers. |
| `split_view` | **N** | `WMSplitView` with WINGs subviews and divider behavior; native pane-size notifications synchronize the portable ratio and refit both borrowed children to the exact granted pane sizes, preserving every control edge. |
| `panel` | **N** | `WMFrame` with `WRFlat` relief; WINGs fills it and it is a real parent widget. |
| `property_grid` | **H** | Compact typed rows with separate labels/scrollbar and a canvas value host parenting native text/check/combo editors; plain values use black text, custom dropdowns retain the native choice-combo enclosure, and background painting cannot cover editor input. |
| `toolbar` | **C** | Menu-themed canvas strip at any edge; momentary/toggle/exclusive tools and configurable image sizes. |
| `canvas` | **H** | Shared WINGs collection frame; the client, rulers, and themed scrollbars are painted by portable code. |
| `shader_view` | **C** | Existing canvas host with the shared image-shader executors, owned source, ordered passes and temporal history; optional GLSL follows live capabilities. |
| `ruler`, `status_bar` | **C** | Shared library-painted non-client strips using WINGs colors/fonts. |
| File open/save/directory | **N** | WINGs open/save file panels centered in desktop coordinates after mapping, including directory-selection mode; owner exposes remain live while their private modal loop moves a panel, and focus returns explicitly when it closes. |
| `message_box` | **N/H** | Native WINGs alert panel, controls, fonts, and modal loop, with the requested frame title and attributed embedded PNG semantic badge. |
## Linux GEMix/AES

The 2026-10-21 color review retains the control kinds below. Portable
painting compensates for the pinned hosted VDI's reversed monochrome index
mapping, and the 32-bit Rasta session disables inversion globally. Full
viewer captures verify white backgrounds and black ink across AES menus,
title bars and window edges as well as portable controls and content.

The 2026-09-05 local-rasta audit retains the classifications below. AES owns
window stacking and menu tracking; child controls share coalesced damage in
their root peer. VDI clipping cannot be widened past the current AES visible
rectangle. Accordion surfaces precede their children, combo popups paint last,
and framed tab pages suppress the redundant enclosure of their list content.
Stock text on images uses the same GEM bitmap font as VDI window text.
Table sliders use the shared drag geometry with flat GEM-style frames,
stippled tracks, and arrow buttons. The 2026-09-07 arrow audit retains **C**
for painted collections and canvases: their shared GEM theme now uses the
original outlined stock-font arrows with shafts in all four directions,
matching AES glyph placement. Pressing inverts the arrow and face, and short
buttons clip inside the frame. The original bitmap glyphs provide the same
appearance if the font resource is unavailable. The custom radio primitive
matches the standard library GEM radio indicator.
The same day's input correction connects icon-grid and tree scrollbars to
that painted geometry: arrows step on press, troughs page, and thumbs retain
capture outside their window until release. Scrollbar gestures preserve item
selection and activation; destroying the collection releases capture. This
also applies to icon grids borrowed by an accordion in a modeless window.
Shared tree painting now preserves manual scroll position when it reapplies
unchanged row metrics, rather than returning to an offscreen selected row.
Control classifications remain unchanged on every backend using that painter.
The status height follows Gemscape and Ted's `gemctl_chrome_layout`:
`max(12, char_h + 4, box_h - 2)`, or 20 pixels with the pinned SDK.
It is slimmer than the AES title strip. The gallery requests that theme metric.
Status parts retain their top rule and leading dividers, but omit bottom and
right borders already supplied by the surrounding window.
List selection explicitly invalidates its own region, including split panes.
Focused editors handle clipboard shortcuts before menu accelerators, and the
event loop requests both press and release edges. GEM's painted tabs default
to a 20-pixel band, configurable with `tab_view::set_tab_height()`; clearing
the optional override restores the theme. Selected bottom/right tabs retain
their sloped tips at the page join. Both splitter axes use three centered
single-pixel grip dots, separated by one blank pixel. GEM's structural paint
pass includes splitters with leaf-control panes. Flat left tabs retain their
page separator beside inactive tabs. AES selector buttons invert until release;
menu teardown occurs before the workstation closes. The matching GEM runtime
restores complete title strips and publishes restored menu-popup pixels.

The same classifications apply to the verified `libgem -> gemd -> AES/VDI`
transport. It moves AES/VDI execution into the server without replacing any
control with a different implementation. Image scanline emission is bounded
by the visible repaint region before crossing the proxy connection.
The input follow-up retains these classifications: hosted USB navigation codes
and LF/CR Enter are translated in the GEMix adapter, and AES queued messages
preserve pointer state across the proxy. Closing an owned window repaints exposed
Native content inside the same update transaction as teardown.
AES desktop/frame redraws now share client occlusion clipping; opening windows
does not erase covered owner content or redraw hidden frames. This is an AES
implementation repair, with no change to control kinds or public interfaces.
The 2026-09-07 frame follow-up keeps the **N/H** classification: AES owns an
untitled, gadget-free host and Native draws its four-pixel `1011` enclosure.
This includes titleless modeless dropdowns as well as modal dialogs. Both
direct and proxy pixel tests check every edge, the requested client size and
the client inset with a canvas painting to its edges.

| Public control | Kind | Current implementation |
| --- | --- | --- |
| `app_wnd`, `modeless_wnd`, `modal_wnd` | **N/H** | AES `wind_create` windows; library dispatcher supplies ownership/modality and the `1011` frame of modal and titleless modeless hosts. |
| `wnd` | **C/H** | AES work-area registration with VDI library painting and dispatch. |
| `main_menu` | **N/H** | The library builds an AES `OBJECT` tree and installs it with `menu_bar`; AES owns normal menu interaction and check marks while portable code maps commands and shortcuts. |
| `button`, `check`, `radio` | **C** | GEM-themed library painting and AES event handling. |
| `list`, `combo_box`, `text_edit` | **C** | Library painting, editing, popup/list, scrolling, and selection over AES/VDI. |
| `accordion`, `tab_view` | **C** | Library-painted headers/tabs, including framed/strip-only pages, and page routing. |
| `icon_view`, `tree_view`, `table_view` | **C** | Library-painted AES/VDI collection controls and virtual scrolling; icon grids and trees share painted/hit geometry for arrow steps, trough paging, and captured thumb dragging, including nested accordion pages. |
| `code_edit` | **C** | Portable document/editor painted through VDI. |
| `split_view` | **C** | Portable pane geometry and splitter dispatch. |
| `panel` | **C** | Nested emulated region with library-owned painting and root-relative hit testing. |
| `canvas` | **H/C** | A document associated through `app_wnd::set_scroll_content` uses native AES frame scrollbars (**H**); nested/unassociated canvases keep library-painted internal bars (**C**). Application content painting stays library-routed through VDI. |
| `shader_view` | **C** | Existing canvas host with the shared image-shader executors, owned source, ordered passes and temporal history; optional GLSL follows live capabilities. |
| `property_grid` | **C** | Compact typed rows reusing the backend text/check/combo editors and canvas scrolling. |
| `toolbar` | **C** | Menu-themed strips on any edge with momentary/toggle/exclusive tools and 16/24/32px images. |
| `ruler`, `status_bar` | **C** | Shared library-painted non-client strips through VDI. |
| File open/save/directory | **N** | SDK `fsel_exinput`, `fsel_save` and `fsel_directory`; SDK-owned layout, modal loop, placement and overwrite confirmation. Portable extension completion retains its additional destination check. |
| `message_box` | **N** | SDK `form_alert` with standard icon, message lines and one to three native buttons; SDK placement and interaction. |

## Microsoft Windows

| Public control | Kind | Current implementation |
| --- | --- | --- |
| `app_wnd`, `modeless_wnd`, `modal_wnd` | **N/H** | Win32 top-level `HWND`; modeless HWNDs stack independently without native ownership, while the portable owner graph retains lifetime and modal exclusion. Modal HWNDs retain native ownership. |
| `wnd` | **H** | Child `HWND` registered by the library for portable paint/input routing. |
| `main_menu` | **N** | `HMENU` check flags, menu separators, mnemonic labels, and `HACCEL` accelerators. |
| `button`, `check`, `radio` | **N** | Win32 `BUTTON` with `BS_PUSHBUTTON`, `BS_CHECKBOX`, and `BS_RADIOBUTTON`; native painting, metrics, focus, and input. Derived controls and partial-border buttons retain `BS_OWNERDRAW` for protected drawing stages. |
| `list` | **N** | Win32 `LISTBOX`. |
| `combo_box` | **N/H** | Win32 `COMBOBOX`; property-grid value cells use owner-drawn text/paper, retaining the native arrow, popup, keyboard and selection behavior. |
| `text_edit` | **N/H** | Win32 `EDIT`; portable validation and clipboard policy subclass it. The 2026-10-20 cursor repair preserves top-level pointer activity when focus enters a stock child; native single/multiline editor cursor and explicit overrides remain effective. |
| `accordion` | **C** | Library child-window class and theme painting. |
| `tab_view` | **N/H** | Common-controls `WC_TABCONTROL` with native classic painting on all four edges, since visual styles do not support bottom/vertical placement. Vertical items use content-sized widths for centered short labels; portable borrowed-page routing and a post-paint separator for strip-only pages. |
| `icon_view` | **N** | Common-controls v6 `WC_LISTVIEW` with native image-list, label, focus and selection painting. Derived controls retain custom stages. |
| `tree_view` | **N** | Double-buffered, Explorer-themed `WC_TREEVIEW` with native glyphs, rows and selection. Derived controls retain custom stages. |
| `table_view` | **N/H** | Report `WC_LISTVIEW` with native headers, cells, selection, images and scrolling. Optional alternating rows supply only a background color. One item post-paint grid-edge pass gives materialized and virtual rows identical line contrast and supports single-axis grids; native grids are omitted in groups and otherwise too faint. Virtual group rows remain custom because `LVS_OWNERDATA` does not support native group view; materialized groups are native. Derived tables retain custom stages. |
| `code_edit` | **C** | Library child-window class and portable document/editor painter. |
| `split_view` | **C** | Library child-window class; Win32 has no stock splitter control. |
| `panel` | **N** | Child window of a Native class whose background brush is `COLOR_BTNFACE`; Win32 fills it and it is a real parent HWND. |
| `property_grid` | **H** | Compact typed rows with separate labels/scrollbar and a canvas value host parenting native text/check/combo editors; plain values use black text, custom dropdowns retain the native choice-combo enclosure, and background painting cannot cover editor input. |
| `toolbar` | **H** | Win32 flat toolbar common control, native image list, toggle buttons and orientation-aware separators. |
| `canvas` | **H** | Child window of the shared Native class; `WM_PAINT` routes to the portable paint path, which draws the client, rulers, and themed scrollbars. |
| `shader_view` | **C** | Existing canvas host with the shared image-shader executors, owned source, ordered passes and temporal history; optional GLSL follows live capabilities. |
| `ruler` | **C** | Shared library-painted non-client strip; Win32 has no stock ruler peer. |
| `status_bar` | **N/H** | Common-controls `STATUSCLASSNAME`; portable parts map to `SB_SETPARTS`/`SB_SETTEXT`, with the library retaining edge reservation and model state. Top sibling Z order and sibling clipping protect the strip from oversized controls after resize. |
| File open/save/directory | **N** | Common Item Dialog (`IFileOpenDialog`/`IFileSaveDialog`, with folder-pick mode). |
| `message_box` | **N** | Win32 `MessageBoxW`. |
## Haiku

The 2026-10-22 layout review retains native controls and corrects their
allocation. BToolBar minimum sizes reserve the complete button/icon height
and width when changing orientation. DateEdit/TimeEdit include their accessory
area in preferred widths, use BTextControl height and center their native
locale-formatted segments by font metrics. BControlLook draws the text frame
and equally sized time arrows; the date field hosts a flat calendar button
inside that frame. The time picker is **H** because these layout and native
drawing adaptations supplement the shared-kit control. Native file panels
center after Show, which otherwise replaces the earlier placement. The
painted status strip keeps its top rule and internal part separators without
outer side rules. Single-line BTextView centering uses its actual line height.

Rechecked 2026-09-05 in the Haiku VM: selection/resize repainting, collection
disclosure, table headings/groups/grid gutters, native four-edge tabs, and
the composed combo controls.
Basic native button/check/radio/list hosts remain hidden until their peer
registration is complete, preventing early custom-draw callbacks.

| Public control | Kind | Current implementation |
| --- | --- | --- |
| `app_wnd`, `modeless_wnd`, `modal_wnd` | **N/H** | `BWindow`; portable owner graph and result contract supplement native subset/modal behavior. |
| `wnd` | **H** | `BView` child host with portable paint/input routing. |
| `main_menu` | **N** | `BMenuBar`, `BMenu`, marked `BMenuItem`, and native separators/shortcuts. |
| `button` | **H** | `BButton` subclass with a library theme-drawing override. |
| `check` | **H** | `BCheckBox` subclass with Haiku-only drawing stages; indicator and label use the same `BControlLook` primitives as custom themed checks. No SDL2/default checkbox painter is linked into Haiku. |
| `radio` | **H** | `BRadioButton` subclass with a library theme-drawing override. |
| `list` | **N/H** | `BListView`/`BStringItem`; selection invalidates one shared paint path, and resizing repaints the entire list to erase old borders. |
| `combo_box` | **H** | Native buttons and `BTextControl` with `BControlLook` frames; the editable child paints only the shared native arrow on editor paper inside the single text border. Both native `BPopUpMenu` lists match the field width and open below it. Child visibility uses local hide counts, independent of hidden ancestors. |
| `text_edit` | **N/H** | `BTextView` and optional `BScrollView`; subclass supplies portable validation. |
| `accordion` | **C** | Library-painted collection `BView`, with background clearing on every invalid region; native-themed headers omit the generic blue focus frame. |
| `tab_view` | **N/H** | Native `BTabView`/`BTab` on all four sides, including native rotated text and label-sized side tabs; `B_NO_BORDER` plus one separator in strip-only mode. |
| `icon_view` | **C** | Library-painted collection `BView`; portable scrollbar geometry uses native `BControlLook` parts and system thumb style. |
| `tree_view` | **N/H** | `BOutlineListView`, `BStringItem`, and native `BScrollView`; custom item drawing adds portable icons and always repaints native latches. |
| `table_view` | **N/H** | `BColumnListView`, `BTitledColumn`, and `BRow`; group fields span all columns, grid lines extend through the latch gutter, and last-column fitting excludes native chrome. Virtual mode uses matching native headers and actual `BScrollBar` children. Both modes honor row-background settings and retain the same native row pitch. |
| `code_edit` | **C** | Portable document/editor painted in a `BView`. |
| `split_view` | **N** | `BSplitView`. |
| `panel` | **N** | Child `BView` with the panel background view color and no `B_WILL_DRAW`; the app_server fills it and it is a real parent view. |
| `property_grid` | **H** | Compact typed rows with separate labels/scrollbar and a canvas value host parenting native text/check/combo editors; plain values use black text, custom dropdowns retain the native choice-combo enclosure, and background painting cannot cover editor input. |
| `toolbar` | **H** | Native shared-kit BToolBar, flat BButton actions, native layout and oriented separators. |
| `canvas` | **H** | Shared collection host `BView`; the client, rulers, and themed scrollbars are painted by portable code. Native `BScrollBar` is not used because the portable scroll range is signed 32-bit content, not view pixels. |
| `shader_view` | **C** | Existing canvas host with the shared image-shader executors, owned source, ordered passes and temporal history; optional GLSL follows live capabilities. |
| `ruler` | **C** | Shared library-painted non-client strip. |
| `status_bar` | **C** | Shared library-painted non-client strip. `BStatusBar` is intentionally not used because it is a progress indicator rather than a footer. |
| File open/save/directory | **N** | `BFilePanel`, configured for files, save, or directories. |
| `message_box` | **N** | `BAlert`. |
## Apple macOS

The 2026-10-21 VM review retains the kind marks below. Parent pointer
trackers leave child cursors alone, so native text fields retain I-beams and
split dividers advertise resizing on hover. Panel/canvas NSViews explicitly
clip to bounds, preserving sibling toolbar strips during property-grid
repaints. Theme button/check/radio primitives draw real NSButtons. Window probes
borrow the actual native hierarchy outside visible bounds; image probes draw
into a premultiplied native bitmap rather than cached-display snapshots. Stock controls still use their own AppKit painting.

The 2026-09-05 audit found portable drawing overrides inside several native
containers. Exact stock controls now bypass them: AppKit paints the buttons,
table/outline labels and images, headers, disclosure buttons and collection
content. Collection item selection uses a native `NSBox` with semantic colors.
Explicit derived controls retain their custom stages. Accordion headers and
borrowed pages occupy an `NSStackView` inside a native `NSScrollView`; the
portable accordion painter no longer overlays the stock stack.
The follow-up uses genuine `NSTabViewItem` page hierarchies rather than a
shared overlay, and native `NSSplitView` thick/thin dividers with correctly
sized panes. Full-width `NSTableView` grids and native row backgrounds use
stronger, dynamically system-derived colors and native clipping; no drawing
override is needed. Single-open accordions fit their expanded page to the
native viewport and leave scrolling to that page, without a second outer
scrollbar unless even the headers cannot fit. Multiple-open mode retains
outer scrolling for its stack of preferred-height pages. Collection image
conversion consistently preserves straight RGBA alpha for native image views.

The image-graphics text path is separate from stock-control painting. It uses
AppKit text rendering with a flipped Quartz transform, then converts a
transparent premultiplied layer to straight RGBA before compositing. The
2026-09-05 regression suite checks upright glyph pixels and partial alpha,
single-open scrollbar ownership, and light/dark grid and stripe contrast.

| Public control | Kind | Current implementation |
| --- | --- | --- |
| `app_wnd`, `modeless_wnd`, `modal_wnd` | **N/H** | `NSWindow`; portable ownership/result state wraps sheets and modal sessions. |
| `wnd` | **H** | `NSView` child host with portable paint/input routing. |
| `main_menu` | **N** | `NSMenu`/`NSMenuItem` check states, separators, mnemonics, and key equivalents. |
| `button`, `check`, `radio` | **N/H** | Stock `NSButton` painting and interaction; only derived controls route to portable drawing hooks. |
| `list` | **N/H** | One-column `NSTableView` in `NSScrollView`, adapted to the portable list model. |
| `combo_box` | **N** | `NSComboBox`. |
| `text_edit` | **N/H** | `NSTextField` or `NSTextView` in `NSScrollView`; delegates enforce portable validation. Borderless read-only text draws transparently on the page. |
| `accordion` | **N/H** | `NSScrollView` and `NSStackView` with native disclosure buttons, labels, images and portable borrowed-page routing. |
| `tab_view` | **N/H** | Stock `NSTabView`/`NSTabViewItem`, one native page hierarchy per item, native layout and all four placements; no owner-drawn separator or page overlay. |
| `icon_view` | **N/H** | `NSCollectionView` in `NSScrollView`; stock items compose native image/text views and selection boxes. Native selection delegates reject disabled items. |
| `tree_view` | **N/H** | `NSOutlineView` in `NSScrollView`, with reusable native text/image cells and native disclosure/selection. |
| `table_view` | **N/H** | Data-source-driven `NSTableView` in `NSScrollView`, with native headers, reusable text/image cells, grouped disclosure controls, grids, stripes and selection. |
| `code_edit` | **C** | Portable document/editor painted in a custom `NSView`. |
| `split_view` | **N** | `NSSplitView` owns divider appearance, tracking and pane allocation; borrowed controls fill the actual panes. |
| `panel` | **N** | Child `NSView` filling `windowBackgroundColor`; a real AppKit parent for every control. |
| `property_grid` | **H** | Compact typed rows with separate labels/scrollbar and a canvas value host parenting native text/check/combo editors; plain values use black text, custom dropdowns retain the native choice-combo enclosure, and background painting cannot cover editor input. |
| `toolbar` | **H** | Flexible-height native flat NSButton tools and NSBox separators in the existing edge surface; AppKit draws states and images. Derived bars retain custom drawing. |
| `canvas` | **H** | Child `NSView` whose `drawRect:` routes to the portable paint path; the client, rulers, and themed scrollbars are painted by portable code. |
| `shader_view` | **C** | Existing canvas host with the shared image-shader executors, owned source, ordered passes and temporal history; optional GLSL follows live capabilities. |
| `ruler` | **C** | Shared library-painted non-client strip; `NSRulerView` is not currently used. |
| `status_bar` | **C** | Shared library-painted non-client strip. AppKit has no direct window-status-bar peer to the portable control. |
| File open/save/directory | **N** | `NSOpenPanel`/`NSSavePanel`, including directory-selection mode. |
| `message_box` | **N** | `NSAlert`. |
## Deliberately portable state

Even an **N** control retains portable C++ state for consistent API behavior:
items and stable IDs, callbacks/signals, validation, model access, owned-window
lifetime, and dialog results. That shared state does not make a control custom;
the classification is based on who owns visible presentation and primary user
interaction.

Conversely, placing a library painter inside a native generic view is **C**, not
**N**. Using a real native scrollbar or container around custom content is
**H**. This distinction is intentional so future reviews do not mistake a
native handle for a native control implementation.

### GEMix nested drawing correction (2026-09-07)

The existing library-painted GEMix containers and canvases keep their
classification. Their background painting shares one ancestry-ordered
pass so tab/accordion paper cannot cover child canvases; split grips are
painted before their panes. This is internal composition, not a new
application-facing control or emulation layer.

2026-09-07: Shared **C** ruler painting now spaces labels by measured text
width, retaining all ticks at dense scales, and clips to its own strip.
The window API regression checks both orientations and graphics-state
restoration. Maestro uses the standard Native ruler with no custom painter.


The 2026-09-07 border audit adds per-edge masks to existing outer frames.
Native controls keep native interaction and use their backend edge adapter;
Windows/macOS buttons with partial frames use their existing staged drawing
path. Windows status bars with partial frames use the shared fallback.
GEM nested text editors now accept a created structural parent, matching
other child controls and enabling compact property-grid composition.

The 2026-09-07 inspector follow-up retains those classifications. Property
labels, frame edges, and scrollbars occupy separate native surfaces so they
cannot obscure editor controls. Native value fields use the panel paper;
toolbar artwork preserves alpha and shares its centered layout with the text.
OPEN LOOK border masking reads the Panel background without constructing a
graphics context for windowless Panel items.

WINGs property text cells use native `WMText` with newlines disabled and
configurable panel paper; `WMTextField` hard-codes white in its painter.
Standalone single-line editors retain `WMTextField`. SDL text-editor painting
now resolves the containing top-level and current ancestor-relative bounds,
matching its existing nested input routing. Motif combos leave traversal
before their native text/list children are destroyed.

The 2026-09-07 inspector sizing/dropdown audit retains the property-grid and
toolbar kind marks above. Custom dropdown cells are library-painted value
surfaces; their titleless native popup owns the factory’s standard control or
canvas. This custom cell is required because native string-list combos cannot
host arbitrary C++ controls or convert arbitrary value types. Native checkbox
labels no longer change allocated widths. WINGs property text uses a flat
clipping host to center its WMText line. OPEN LOOK choice-stack marks remain
content and are excluded from border masking; toolbar commands omit them.

## Input and background-service audit — 2026-10-06

Physical-key translation and base focus/reset bookkeeping were added to the
existing adapters. SDL editor/combo logical focus now participates in the
portable input tree; source-editor focus calls the shared base. These changes
do not replace any stock widgets or change N/H/C/E classifications. Audio,
UI dispatch and child ownership are services, not custom controls. Vision's
`--infinity-test` draws a diagnostic client using the existing `app_wnd` and
stock controls; no new library control kind was introduced.

The CRT terminal acceptance application combines the existing native editor,
buttons and menu with `shader_view`; it introduces no new public control.
The `shader_view` classification remains **C**, since programmable image
processing has no equivalent standard native widget.

The full CRT monitor housing and glass are computed by the external shader
package. They introduce no new control or backend-painted frame; the existing
`shader_view` **C** justification applies.


The 2026-10-14 shader handoff review retains every `shader_view` **C** mark
and its existing programmable-image justification. WGL/CGL now reject nested
activation and check caller restoration; shared renderer cleanup never follows
a failed restoration into the caller's context. Linux toolkits share the EGL
adapter, and pacing/status/UI-delivery corrections apply in the common layer.

The 2026-10-14 macOS follow-up retains **C** for `shader_view`: the SDK profile
constant correction enables the existing private CGL renderer without adding
a stock control. The real CGL handoff test and original-GLSL terminal smoke
pass on `leia`; no visual/performance acceptance is inferred.


The 2026-10-15 standards review retains the existing control kinds. No Amiga
control implementation exists; the new runtime qualification is not a backend
and receives no speculative N/H/C/E entries. The non-Amiga repair pass fixes
callback/peer lifetime, creation rollback and native-close policy without
replacing native controls or introducing a new painted control. All existing
C justifications remain applicable. Verification and narrow SDK exceptions are
tracked in [ADJUST.md](../ADJUST.md); a kind mark does not certify exhaustive
lifetime, threading or sanitizer correctness.

The final Haiku runtime follow-up repairs button peer publication before native
attachment; the control remains a BButton with the same H classification and
shared themed border-mask drawing. The existing inspector runtime test exercises
actual button drawing, all sixteen border masks and owner recreation.

The Haiku OSMesa addition retains shader_view's C classification: programmable
image effects have no stock native widget. Optional GLSL software rendering
returns image pixels to the existing canvas compositor and adds no custom
window chrome. Actual rendering and context tests pass with Mesa softpipe;
this is not a GPU acceleration or visual approval claim.


## GTK Wayland and elementary OS (2026-10-20)

These separate toolkit selections share the private GTK 4.14 Wayland adapter.
The elementary specialization calls Granite 7's C API from C++.

| Public control | WAYLAND | ELEMENTARY | Current implementation |
| --- | --- | --- | --- |
| `app_wnd`, `modeless_wnd`, `modal_wnd` | **N/H** | **N/H** | GTK application windows and header bars; modeless top levels stack independently, modal windows retain native transience. Portable ownership and close policy remain. |
| `main_menu` | **N** | **N** | GMenu/GAction (boolean state for options) and GtkPopoverMenuBar. |
| `button`, `check`, `radio` | **N** | **N** | GtkButton and GtkCheckButton; portable radio groups and silent setters. |
| `list`, `combo_box` | **N/H** | **N/H** | GtkListBox/scroller; GtkDropDown for selection and the native GTK 4.14 GtkComboBoxText for editable fields. |
| `text_edit` | **N** | **N** | GTK entry/text view; elementary single-line fields use GraniteValidatedEntry. |
| `accordion` | **N/H** | **N/H** | GtkExpander sections with borrowed portable pages. |
| `tab_view` | **N/H** | **N/H** | GtkNotebook and portable page lifecycle. |
| `split_view` | **N/H** | **N/H** | GtkPaned and portable ratio/borrowed children. |
| `icon_view` | **N/H** | **N/H** | Virtual GtkGridView with native selection and RGBA textures. |
| `tree_view` | **H** | **H** | Native GtkListBox rows, texture-backed GtkImage children and disclosure buttons adapted to the stable-ID hierarchy. |
| `table_view` | **N/H** | **N/H** | Virtual GtkColumnView and lazy GListModel for stock tables; shared Cairo rendering for groups, alternating/headerless layouts and derived drawing. |
| `code_edit` | **N/H** | **N/H** | GtkSourceView 5 for stock editing; shared Cairo rendering for application overlays and derived drawing, with one canonical portable document. |
| `panel`, `canvas` | **H** | **H** | GtkOverlay/GtkFixed child hosting and GtkDrawingArea/Cairo application painting. |
| `property_grid` | **H** | **H** | Portable property layout and native entry/check/combo editors. |
| `toolbar`, `ruler`, `status_bar` | **C** | **C** | Portable edge-strip composition using Cairo/Pango and native GTK CSS parts. |
| `shader_view` | **C** | **C** | Shared canvas image programs and EGL image compositor. |
| File open/save/directory | **N** | **N** | Asynchronous GtkFileDialog with cancellable peer lifetime. |
| `message_box` | **N** | **N** | GtkAlertDialog; elementary uses GraniteMessageDialog. |

Native widget presentation does not establish every portable custom-paint hook
or advanced model feature; the current limits are recorded in the feature
matrix and backend open issues.

The 2026-10-20 GTK interaction repair retains these kinds: native buttons
remain **N**, menus **N**, and panel/canvas composition **H**. Fixed child
hosts participate in pointer targeting; background controllers run only at
the target phase, preserving native child input. The 2026-10-21 resize
correction excludes those hosts from overlay measurement and clips them to
the viewport, so current client-filling bounds do not retain enlarged minimums.
Top-level default sizes account for GTK header/menu chrome. Menu mnemonics
translate parsed portable labels to GTK underscore syntax, escaping literal
underscores and preserving ampersands.

The 2026-10-20 GTK close-lifetime repair retains all GTK/elementary control
kinds. Each peer now owns its root GTK widget reference rather than relying
on container ownership. Native removal retains the parent across synchronous
unmap callbacks. The close regression reproduces parent destruction from a
child input reset, checks balanced reference release, and exercises native
unmap reentry and closing a populated window with an editor focused.

The 2026-10-20 GTK theme audit retains the live-control kinds. Theme drawing
now snapshots actual GTK/Granite controls and uses GTK native CSS-part functions
for custom surfaces, frames, focus, selections, headers and scrollbars; it no
longer uses `emulated_theme`. Toolbar, ruler and status-strip **C** marks still
describe portable composition/behavior, not a separately emulated widget skin.
The same native pixels are composed into both window and image graphics, with
a peer-owned offscreen renderer cache. The pixel-parity fixture independently
captures live controls, including complete borders, padding and margins.

GTK window theme stages retain vector rendering through Cairo's device matrix
and clip; image stages rasterize the same GTK nodes. The native-theme fixture
passes 96 exact live-control comparisons, including controlled 2x window
frames, offsets and clipping. This verifies steady-state rendering of the
tested controls, not every CSS animation frame or physical display scale.

The 2026-10-20 modeless stacking follow-up retains the GTK/elementary **N/H**
window classification. Modeless windows omit GTK transience; modal dialogs
retain it. Portable ownership continues to govern lifetime.

Visible-owner macOS message boxes use native NSAlert sheets, preserving the
synchronous result while AppKit attaches and positions the alert on its owner.
A hidden owner uses AppKit application-modal presentation.


## AppKit sizing and navigator refinement — 2026-10-22

Mac edge toolbars remain **H**: flexible-height NSButtons with native hover and
selected feedback replace the fixed-height accessory bezel. Their native
alignment rectangles grow with the configured icon size on either axis. The
matching toolbar primitive uses the same native style. Stock borderless buttons
turn off their native bezel entirely; partial masks retain rounded native
painting and restore the bezel when an edge returns.

Date and time pickers are **H** compositions of native AppKit controls.
One standard-height NSTextField bezel uses the adaptive native control color.
Dates contain a borderless text-only NSDatePicker and native calendar button,
with no stepper. Times retain the native editor and built-in stepper. Native
baseline metrics align text after sizing the editor, image-cell padding aligns
the calendar symbol, and the time stepper meets the field's right edge. The
enclosing native field clips decoration to its bounds. The 2026-10-22 rendered
alignment follow-up retains both **H** kinds and the native AppKit painters.
The popover still uses the native graphical NSDatePicker and shared validation.
The macOS time picker is now **H**, because a native outer field encloses it.

Mac settings rows use 24-pixel images and 32-pixel page heights. Vision supplies
shared, embedded Font Awesome Free tiles to every backend rather than generic
filesystem icons; its existing text-only adapters retain native text lists.
The artwork and license are recorded in `src/assets/navigation/README.md`.

GTK/Open Look/Window Maker control review (2026-10-23): editable GTK combos
retain **N** native GtkComboBoxText, with popup focus following an exact typed
match. GTK tool primitives keep native button rendering; their separate
labels now use native button foregrounds. OPEN LOOK editors retain **N/H**
PANEL_TEXT/PANEL_MULTILINE_TEXT with the same native font; search has an
explicit regular-font Search: label. Its flattened **N** structural Panels
restore descendant stacking when a page maps after its pickers. WINGs text
views retain I-beam cursors in their native view state, and code editors
acquire keyboard focus on first mapping. WINGs dates remain **H** native
text/arrow fields, fitting their text instead of the whole page allocation;
the native-button calendar has a themed enclosing frame and is at least as
wide as the visible field.

GEM/Athena/Motif/GTK review (2026-10-23): GEM and Athena pickers retain their
existing **H** text/arrow composition, with text-fitting widths and
half-character horizontal margins. Athena uses square native Command time
buttons and an arrow cursor on its native calendar shell. Motif keeps native
ToggleButton font resources for both checkboxes and radios, an I-beam over
native editors, and a native shell border on the calendar popup under
CDE. Date fields retain the ordinary native combo enclosure.
GTK toolbar bezels remain CSS-rendered **C** theme composition; native CSS
background/frame parts now fit narrow vertical items without clipping a wider
minimum-size button widget. GEM modal input blocking no longer dims parent
commands; input routing remains blocked.


OPEN LOOK/WINGs/CDE picker review (2026-10-23): existing native/hybrid kinds
are retained. OPEN LOOK search/list spacing uses native item rectangles;
its picker fields fit the native value font, character margins and arrows.
Repeated time stepping preserves the native component selection/caret. The
pinned XView private text/list-state headers are confined to that adapter
because PANEL_TEXT exposes no public insertion-position property and PANEL_LIST
exposes only whole-row viewport heights. Native list painting/input still own
the frame, row selection and scrolling; the extended bottom area stays empty. WINGs time fields
fit their text and native arrow column. Their paired WINGs-relief time buttons
have equal heights, with any spare odd pixel between them. The arrow glyphs
use mirrored pixel rows to avoid X11 polygon edge rules giving the upward
and downward triangles different visible sizes. Native-desktop pixel checks
cover six even/odd field heights; the **H** kind is unchanged.
Motif calendar popups have their
own native shell border, while date fields retain ordinary XmComboBox styling.
Native Motif time arrows use equal odd square geometry, centered as a pair,
and flat native glyphs so their visible silhouettes match.
Inspector text, numeric, boolean, choice and arbitrary-dropdown values use
one control font and black ink with matching entry paper. Ordinary native
toggle fonts outside the property grid are unchanged.

Haiku follow-up (2026-11-04): BeAPI owns activation focus and menu geometry.
The plain client receives focus only when none exists, and native frame size
includes the menu outside the requested client. All control kind marks remain.

Haiku painting follow-up (2026-11-04): collection hosts now use a reusable
BeAPI bitmap for composition and present completed damage in one copy.
Native widgets remain native, and no control kind marks or public APIs change.


GEM debugger follow-up (2026-11-05): shared source-editor rendering protects
its outer frame from first-row highlights. GEM's updated AES supplies thin
resize frames for windows without scroll controls; Native continues to
request `NAME | CLOSER | FULLER | MOVER | SIZER` through its existing backend.
No application-specific layout or control-kind changes are involved.


GTK scroll follow-up (2026-11-05): Wayland/Elementary convert wheel clicks
to canvas pixels while preserving smooth pixel distances and per-axis
fractions. Control implementation kinds and the public API are unchanged.


### Haiku wheel direction (2026-11-05)

Haiku collection hosts invert BeAPI wheel deltas to Native's up/left-positive
convention, preserving the 24-pixel step for canvases and one-line code-editor
scrolling. Both axes are delivered independently and zero deltas emit no
movement. Top-level window wheel events use the same direction convention.
The public API and control implementation classifications are unchanged.

### GEM toolbar audit, 2026-11-10

The toolbar remains **C**: the SDK exposes chrome layout and drawing helpers,
but no widget implementing Native's arbitrary-edge command/hosted-control
contract. Its metrics now call `gemctl_chrome_layout`, command slots match
Gemscape/Ted, and hosted controls use a one-pixel inset. Canonical Ted command
artwork is centralized through `standard_icon`; applications need no GEM
headers or local copies. Existing Native tree/table/combo/split controls remain
the public reuse boundary; no application-owned replacements are needed.

Tab selector update (2026-11-10): `tab_view` retains every backend kind listed
above. The optional `selection_only` model uses the same peers/drawing stages
and needs no application page windows. No new control or painter was added.
`tab_strip` remains **C** for API compatibility; new external-content selectors
should use the optional `tab_view` mode. Isaac has migrated to that path.

GEM file-filter correction (2026-11-18): open/save selectors retain their
AES-native **N** implementation. Native passes every nonempty wildcard in the
configured filter groups as a semicolon-separated expression, rather than discarding
all but the first pattern. The GEM selector revision `de90fd423a88b7091a0ae3309dacac8531765eb6`
provides the editable Filter field and multi-pattern matching; SDK 1.5.5
predates that selector revision.

The earlier OPEN LOOK SDK 2 caption patch centered ordinary OLGX
push-button captions, including native dialog buttons. SDK 3 replaces that
offset calculation with the upstream aligned-button API. Menu rows and menu-mark buttons retain their alignment.
Deploy the matching XView and OLGX libraries together. Native buttons remain
XView controls (N); this changes the toolkit renderer, not application painting.

Validation (2026-11-24): SDK 2 built successfully; Blaise passed 1,507/1,507
OPEN LOOK desktop assertions plus physical search typing/clearing. Its eight
secondary window types were captured under Xephyr/olwm and reviewed for centered
button captions and spacing, including small Compose and Address Book windows.
This is consumer acceptance coverage, not an exhaustive Native dialog suite.

OPEN LOOK single-line text fields (2026-11-24) center their intrinsic XView
item height within the portable allocation on creation, movement and resizing,
so form and toolbar captions share the text baseline. Multiline fields retain
their existing placement. The controls remain native XView items (N).

### Table header UAT follow-up

GTK painted tables now host real GtkScrollbars, matching the non-overlay native
column view. WINGs/Motif sort glyphs use the palette-aware disclosure-family
triangle; Windows retains native header arrows via HDITEM flags. Haiku retains
BColumnListView titles and body with model-owned sorting. Its divider filter
redraws from updated widths instead of allowing native resize blits to copy
spanning group labels. AppKit keeps native header cells and center reorder,
with eight-point divider tracking, a twelve-point reorder exclusion margin,
and body cursor tracking. Its plain table style omits native section padding
between collapsed group rows. See the
[UAT register](../uat/ISSUES.md) for manual acceptance status.

OPEN LOOK controls retain their native XView classification; their item cleanup
uses the same posted queue as parent frames to preserve teardown ordering.

### File and folder filter audit (2026-11-28)

Open/save/folder adapters retain their existing classifications. AppKit remains
**N**, using native sheets and a native File type accessory popup. Motif remains
**N/H**, populating FileSelectionBox's file list through its search hook; WINGs
remains **N** with SDK filename matching repaired for open and save. XView remains
**N**, including its disabled appearance for nonmatching files and bounded native
text scrolling. GEM remains **N**, accepting the union of every filter group.
Athena remains native-widget **H**; SDL retains its approved **C** browser.
Shared semicolon normalization changes no rendering layer. See the
[file-dialog audit](../uat/runs/2026-11-28-file-dialogs.md) for verified scope.

File-dialog cleanup (2026-11-28): Athena remains **N/H** and SDL2 remains **C**.
Their choosers run inside Native; the unused Zenity/KDialog process adapter is
removed, and filename suffix completion uses the shared internal helper.
No external desktop helper is required by either chooser.

### Whole-library parity audit (2026-12-03)

Every public control was checked against every backend; all have a native,
hybrid, custom or external implementation, and no backend method is a stub.
Two file-chooser implementations changed without changing their kind. Motif
remains **N/H**: an open request with multiple selection switches the native
FileSelectionBox list to extended selection and returns every selected file.
SDL2 retains its approved **C** browser, whose shared `table_view` now accepts
multiple file rows, or folder rows for a multiple directory request. Athena,
XView, WINGs and GEM keep their single-selection standard selectors. Pointer
drag capture on AppKit, Haiku and GTK reuses the native press grab and adds no
control. Vision's new UAT workbench uses only existing public controls.
Hosted toolbar controls are now created before placement and centered on the
height they keep; toolbar kinds are unchanged. `standard_icon` is artwork, not
a control: GTK, AppKit and Windows now return their desktop catalog's command
images (GTK icon theme, SF Symbols, WinUI glyph font) instead of null.

