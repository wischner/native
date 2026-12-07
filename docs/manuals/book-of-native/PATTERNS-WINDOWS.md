# Patterns: Windows And App Windows

OpenMotif modal windows use `XmDialogShell`, so CDE supplies the same base
palette to their controls and theme probes as to native message boxes.
The main work widget receives its requested dimensions before management;
an empty intermediate widget must not shrink the dialog during creation.
OpenMotif sizes top-level shells around the requested drawing area, adding
the negotiated menu/main-window reservation. Initial showing and live
dimension/bounds setters preserve that work area under CDE font resources.
Perpendicular rulers share a themed corner painted before either strip.

Windows top-level hosts clip background painting around native child HWNDs.
Geometry changes use `SWP_NOACTIVATE`, so relayout and splitter dragging do
not steal activation. Beginning and ending a modal session synchronizes
native enablement across the thread's library top-level windows, including
modeless siblings; the active modal branch alone remains interactive.

This chapter expands Section 5 of the architectural standards. `wnd` defines
the portable behavior shared by top-level windows and child controls. Backend
code supplies native resources without changing that behavior.

## Responsibilities of `wnd`

The base class owns or records only portable state:

- Cached bounds.
- A non-owning parent and non-owning child list.
- A non-owning list of attached non-client edge elements.
- An owned layout manager.
- A cached system mouse cursor.
- Access to a lazily created graphics abstraction.
- Lifecycle, geometry, paint, and input signals.
- Invalidation and lifecycle entry points.

Derived classes add properties and signals specific to one kind of window.
`app_wnd`, for example, adds a title, icon, menu, and menu-command signal. `button`
adds its text and activation signal. `check` and `radio` add selection state,
while `list` adds an item model and single-selection signal. `text_edit` adds
single-line or multiline UTF-8 editing, read-only state, live validation, and
selection-aware clipboard commands.

Checkable
menu commands are declared with `menu_check_item{id, label, checked}`.
Their boolean lives in `main_menu`; silent `set_checked` calls update the
attached native resource, while `get_checked` also works before creation or
after destruction. Ordinary commands and unknown IDs are unchanged by the
setter and read as false. `on_native_menu` applies the toggle before emitting
`on_menu`, so the handler sees the new state and can silently override it.
Blocked input does not toggle or emit. Callback code must not access the
owner after notification because the handler may destroy the window/menu.
Each backend recreates native marks from the retained model on attachment.

Win32 uses menu check flags, AppKit uses `NSMenuItem.state`, Haiku uses
`BMenuItem::SetMarked`, and GEM uses AES `CHECKED`/`menu_icheck`. GTK Wayland
and elementary share boolean stateful GActions. Motif uses `XmToggleButton`
with non-notifying state updates; Athena uses SmeBSB's native left bitmap.
XView uses a native toggle menu for a group containing checkable commands;
ordinary commands in that group clear their transient selection. SDL2 and
Window Maker update their existing popup models and paint a separate tick
gutter. The native resource never replaces the portable state as authority.

OPEN LOOK menu titles are native XView `PANEL_BUTTON` items with
`PANEL_ITEM_MENU`. Native uses the standard `window_fit_height()` call and
reserves the resulting panel height above the client area. Compact menu
sizing belongs to XView: the updated toolkit gives horizontal menu-button
panels two pixels below the lowest item, including wrapped rows. With its
default four-pixel top inset, a single row is the button height plus six
pixels. Older SDK/runtime libraries retain XView's font-dependent bottom
margin; rebuilding Native alone does not update the toolkit. Vision paints
a blue strip at client `y = 0` to make this boundary visible.

Painted controls share two public intermediate bases. `custom_control` owns
focus state and active-theme synchronization. `collection_view` identifies
painted item collections and adds an optional pixel-based vertical offset;
icon and tree views use that offset, while tables retain row-based scrolling
and accordions retain their disclosure layout. The bases carry no toolkit
types and do not erase each control's specialized navigation contract.

`owned_wnd` adds a separate top-level owner relationship. Its public concrete
bases are `modeless_wnd` and `modal_wnd`; neither is a control or a layout
child.

GEMix modal windows and titleless dropdowns use untitled AES hosts without
title-bar gadgets. Their four-pixel border reads black, white, black, black
from outside inward. The backend excludes this enclosure from portable client
geometry and input
coordinates, and clips its painting to AES-visible rectangles. Canvas content
cannot overwrite any of its four edges. Other modeless and ordinary application
windows retain their normal titled AES chrome.

These controls are real `wnd` subclasses. Backends use native widgets where
the platform supplies them: Athena Toggle/List/AsciiText, Motif
ToggleButton/List/Text, XView Panel controls, Win32 BUTTON/LISTBOX/EDIT, Haiku
BCheckBox/BRadioButton/BListView/BTextView, and AppKit
NSButton/NSTableView/NSTextField/NSTextView. Window Maker uses WINGs
command/switch/radio buttons, lists, text fields, and text views. SDL2 and
GEMix integrate equivalent controls into their toolkit-owned drawing and
input paths.

Native window handles, widgets, views, renderers, device contexts, and toolkit
callbacks never belong in these public classes. Each created window's opaque
peer owns its backend state; callback-facing handle recovery remains in
private bindings.

## Window lifecycle

X11's Native-owned client, panel and collection containers specialize Athena
Form geometry. Child preferred sizes cannot resize or unmap their parent;
portable layout owns their bounds. Standard Athena controls retain native
input and painting, with native borders included inside assigned rectangles.
Configure handling reads current Xt dimensions instead of feeding stale
queued sizes into a new layout pass.
Zero native geometry requests use the assigned portable extent (with a
minimum one-pixel backing). This also handles Paned's temporary zero-size
sentinel during orientation changes without sending an invalid X request.

A window moves through a small, consistent lifecycle:

```text
constructed -> created -> shown -> destroyed
                    ^                 |
                    +-----------------+
```

Construction records portable state. It must not create a native resource.
This lets application code configure properties, parents, layouts, and signals
before a backend is involved.

`create()` must be idempotent. On its first successful call it:

1. Verifies lifecycle prerequisites.
2. Marks the object as being in its creation transaction.
3. Resolves cached bounds through `constrain_bounds()`, then calls the
   backend's protected `create_native()` hook, which creates the
   native resource and registers bindings.
4. Applies the cached cursor to the new resource.
5. Leaves the object marked as created.
6. Emits `on_wnd_create` exactly once for that creation.
7. Synchronizes attached non-client resources while the window remains
   created, independently of public signal propagation. This creates toolbar
   input surfaces before painting and also covers owner recreation.

The public lifecycle functions are non-virtual and non-`const`. Derived
controls implement only `create_native()`, `show_native()`, and
`destroy_native()`; they do not repeat the idempotence or portable event
policy. All shared allocations and backend/property hooks belong to the same
rollback transaction. Failure restores uncreated/invisible state and releases
any partially acquired backend resource before discarding peer state.

`on_destroy_completed()` is a protected final stage after native teardown and
peer release. Modal completion uses it, so a subscriber can recreate or delete
the dialog without a returning old teardown destroying the new peer. Internal
continuations use both C++ object and native-resource generation guards; a
recreated resource does not make an old paint/create callback current again.


A repeated call while the resource exists does nothing. If a destroyed object
supports creation again, the next successful creation is a new lifecycle and
may emit one new create event.

`show()` requires a created resource. It exposes that existing resource,
makes `get_visible()` true after the backend hook succeeds, and does not
substitute for creation. It reapplies the cursor because some toolkits only
create the resource that owns a cursor when the window is realized for show.
Synchronous system panels are the exception to the ordinary lasting-visible
transition: they can finish and destroy themselves inside `show_native()`.
The common `show()` path detects that completion, leaves visible state false,
and does not apply a cursor to the already-completed resource.

`destroy()` is also idempotent. It destroys child resources as required,
releases graphics resources, removes bindings, destroys the native resource,
and clears the created state. Destruction initiated by a toolkit must converge
on the same shared state through `on_native_destroy()`.
Resource dependency order is part of the backend hook: SDL releases its
renderer before `SDL_DestroyWindow`, while the application loop retains
ownership of process-wide cursor and video shutdown until all callbacks have
unwound. WINGs recursively destroys a native view tree, so its application
window hook first destroys each portable child while the corresponding native
parent is still valid. This child-first order prevents duplicate native
destruction and stale bindings.

The same rule applies to a window-manager close command. A backend must not
leave the portable object marked as created after its native window has been
dismissed. Closing and then opening the same object is a fresh
`create()`/`show()` lifecycle; on OPEN LOOK `ACTION_DISMISS` follows this path, while
`ACTION_CLOSE` means iconify. OPEN LOOK owned windows are XView subframes
of their owner so dismissing one cannot be interpreted as quitting the root
application frame.

Applications can override `app_wnd::request_close()` to confirm unsaved
work. The default calls `destroy()`. An override may return with the window
still created, show an asynchronous dialog, and call `destroy()` after
acceptance; cancellation leaves the window usable. Explicit destruction
and destructors remain unconditional resource cleanup.
Desktop backends route window-manager close requests through this hook.
Explicit `destroy()` remains unconditional cleanup. A deferred or cancelled
request leaves the native window and application loop alive; accepting it
later performs normal teardown.

## Resolving control geometry

The protected `constrain_bounds()` hook preserves geometry by default.
Creation calls it inside the resource transaction before the backend creates
its view. `set_bounds()` caches its resolved rectangle; `set_dimensions()`
uses only its dimensions and preserves the existing position. The latter
must not move an input farther down on each repeated size request.

Entries, both combo styles and date/time pickers share the active theme's
standard input height. A created ancestor supplies metrics; before then,
construction retains portable bounds. A taller bounds allocation centers the
standard-height input, and the resulting cache matches its interactive field.
Multiline editors continue filling their allocation. A zero-height layout
allocation remains zero.

GEM supplies a 24-pixel `form_control_height` for standalone single-line
fields, combos and date/time pickers. Default-height (28-pixel) buttons resolve to the same
24-pixel height; explicit non-default button heights remain unchanged.
Property grids, toolbar hosts and settings controls retain
the compact `text_edit_height` throughout their child hierarchy. Other
backends leave the optional form metric at zero and retain their dimensions.

Non-client reservation gives status bars priority at the bottom edge, before
other bottom strips regardless of attachment order. Bottom toolbars stack
above the footer. A status bar rejects a non-bottom edge. GEM excludes the
inner rule only for legacy four-pixel compact frames and compensates in the
inverse size conversion. SDKs with plain one-pixel frames need no extra inset.
Footer bounds span the normalized client width without a corner cutout;
SDK 1.5.2 supplies the plain frame without the old gutter or grip strokes.
Native-scrollbar frames and nested document hosts retain their geometry.

## Parent and child relationships

Parents and children refer to one another but do not own one another. The
application controls their C++ lifetimes. Destroying a C++ parent detaches
surviving child objects, and destroying a child removes it from the parent's
portable child list.

A child control needs an assigned, already-created parent before its own
native resource can be created. This ordering matters because most toolkits
require the native parent handle during child creation.

The main window's create signal is the standard place to create controls:

```cpp
class main_window final : public native::app_wnd
{
public:
    main_window()
        : native::app_wnd("Vision"),
          accept("Accept") {
        on_wnd_create.connect(this, &main_window::handle_create);
    }

private:
    native::button accept;

    bool handle_create() {
        accept.set_parent(this);
        accept.create();
        accept.show();
        return false;
    }
};
```

Keeping the button as a member makes its C++ lifetime cover the connection and
the main window's active event loop.

Parent assignment must reject hierarchy cycles. Reparenting a created object
must also preserve the backend's lifecycle requirements; an uncreated parent
cannot receive a created child.

## Owned top-level windows

Use an owned top-level window for a palette, inspector, auxiliary document
view, or dialog that remains associated with another application window but
needs independent screen geometry:

```cpp
class inspector_window final : public native::modeless_wnd
{
public:
    explicit inspector_window(native::app_wnd &owner)
        : native::modeless_wnd(
              owner, "Inspector", native::rect(720, 100, 280, 480)) {}
};
```

`get_owner()` reports the borrowed top-level owner. `get_parent()` remains
null, because the inspector is not clipped, positioned, or arranged as a child
control. Its bounds use the same virtual screen coordinates as `app_wnd`.

The application owns both C++ objects. The owner should normally outlive its
owned windows, but the portable owner graph safely detaches surviving objects
in either destruction order. Destroying the owner's native resource destroys
owned native resources first.

A modeless window remains in the ordinary application event dispatcher, so its
buttons, lists, editors, and other children are as interactive as controls in
the main window. Closing any owned window releases capture and restores focus
to the previous eligible application window; the next click is an ordinary
control action, not a focus-only click. SDL requests focus click-through and,
for window managers that still consume an activation press while retaining its
release, reconstructs that one transition for the control under the pointer.
Window Maker additionally invalidates the surviving owner after either a
modal or modeless close, because removing a WINGs top-level view may expose
owner pixels without producing an immediate portable paint request.

Windows and GTK Wayland/elementary modeless windows have independent native
top levels (GTK modeless windows have no transient parent): either the
main window or a modeless window can be brought to the front. Their portable
owner still controls lifetime and modal exclusion. Modal windows retain native
ownership. Other backends express the relationship with an Xt transient
shell, an AppKit child window, a Haiku
floating subset, a WINGs top-level window tracked through the portable owner
graph, or an event-loop association on toolkits without native ownership.

`app_wnd::get_native_title_visible()` returns `true` by default. A specialized
compact tool window may override it before native creation and paint one
client caption instead. Compact OPEN LOOK tool windows use this hook so
the draggable tool caption is not duplicated by an outer OLWM title.

## Modal dialogs

Motif top-level shells use explicit keyboard focus. Native text fields keep
typing until another control is clicked or keyboard traversal moves focus;
moving the pointer across a second editor does not redirect keystrokes.
Motif shells, notebooks, split views and panels release portable child peers
before Xt recursively destroys their native descendants. This lets icon and
tree peers detach their pixmaps safely. Owned-shell destruction relies on
Xt's callback-safe destruction phase rather than a separate timeout.

`modal_wnd` adds a result-bearing owner-modal session. It uses the same
construct, create, and show lifecycle as other windows:

```cpp
class confirm_window final : public native::modal_wnd
{
public:
    explicit confirm_window(native::app_wnd &owner)
        : native::modal_wnd(
              owner, "Confirm", native::rect(260, 180, 360, 160)) {}
};

confirm_window dialog(window);
dialog.on_modal_close.connect([](native::dialog_result result) {
    return result == native::dialog_result::accepted;
});
dialog.create();
dialog.show();
```

Showing the dialog starts modality and gives it focus. The application event
loop continues, so paint, resize, and destruction events remain live, but the
owner and its other owned branches cannot receive user input. Calling
`close(dialog_result::accepted)` or
`close(dialog_result::cancelled)` destroys the native dialog, restores the
previous eligible window, and emits `on_modal_close` exactly once. Closing it
through the window manager is cancellation.

Modal sessions stack. A second dialog should normally use the first dialog as
its owner; closing it restores the first dialog while the original owner stays
blocked.

File-open, file-save, folder, print, color, font, message, and similar system
dialogs are modal windows under this model. A backend may present an operating
system panel instead of a drawable Native window, but it must adapt that panel
to the same owner, modal-session, focus restoration, result, and close-signal
contract. Native dialogs do not get a separate nested portable event loop.
An SDL synchronous alert or chooser may run a backend-local wait while its
public call is on the stack, but that wait must keep painting and routing the
active dialog and restore its owner before it returns.
WINGs file and alert panels likewise run private event dispatch. The Window
Maker adapter handles owner expose events synchronously and schedules portable
callbacks through WINGs idle turns, so moving or completing a panel cannot
starve repaint or leave the owner unresponsive. A returning file panel also
raises, focuses, and invalidates its owner before reporting its result.

## File open and save dialogs

`open_file_dialog` and `save_file_dialog` specialize `file_dialog`, which in
turn specializes `modal_wnd`. They are logical system-panel objects: their
owner and result semantics are window semantics, but they have no paintable
client area and do not use ordinary window geometry hooks.

Configure the dialog, connect its completion signal, then create and show it:

```cpp
native::open_file_dialog dialog(window, "Open drawing");
dialog.set_initial_path("/home/user/Documents");
dialog.set_filters({
    {"Images", {"*.png", "*.jpg", "*.jpeg"}},
    {"All files", {"*"}}
});
dialog.set_allow_multiple(true);
dialog.on_modal_close.connect([&](native::dialog_result result) {
    if (result == native::dialog_result::accepted) {
        for (const std::filesystem::path &path : dialog.get_paths())
            open_document(path);
    }
    return false;
});
dialog.create();
dialog.show();
```

`get_path()` returns the first selected path and is convenient for the common
single-file case. `get_paths()` preserves chooser order. A cancelled dialog
has no selected paths. Paths use `std::filesystem::path`; `file_filter`
patterns remain text in familiar forms such as `*.png` and `*.txt`. Shared
setters normalize `*.txt;*.md` into separate alternatives and treat `*.*` as
all files. Windows/GTK/Mac retain named filter choices; single-mask adapters
combine every group. AppKit uses a native popup and a filename delegate for
non-extension wildcards. Motif searches into its native file list; the pinned
WINGs SDK applies the supplied alternatives while retaining native navigation.
The [file-dialog audit](../../uat/runs/2026-11-28-file-dialogs.md) records exact
backend behavior and test scope.

A save dialog adds the filename-specific options:

```cpp
native::save_file_dialog dialog(window, "Export image");
dialog.set_initial_path("/home/user/Pictures");
dialog.set_suggested_name("drawing");
dialog.set_default_extension("png");
dialog.set_confirm_overwrite(true);
dialog.set_filters({{"PNG image", {"*.png"}}});
dialog.on_modal_close.connect([&](native::dialog_result result) {
    if (result == native::dialog_result::accepted)
        export_image(dialog.get_path());
    return false;
});
dialog.create();
dialog.show();
```

Adapters that append a suffix after native selection use
`detail::complete_file_save()` to confirm replacement at the final path. It
retains a lifetime guard around the nested native confirmation; a declined
replacement completes as cancellation. Backends that complete names before
their native confirmation retain that path. Athena and SDL2 use the shared
`detail::add_default_extension()` helper before checking their destination;
they do not launch Zenity or KDialog processes.

Use the close signal instead of assuming completion occurs before or after
`show()` returns. Windows, GEM, WINGs, Athena and SDL2 use synchronous chooser loops;
GTK, AppKit and Haiku panels and the Motif/XView widgets complete through
their native event dispatch. Both forms produce the same signal and result.

The backend selection follows native facilities: GTK `GtkFileDialog`,
Windows Common Item Dialogs,
AppKit `NSOpenPanel`/`NSSavePanel`, Haiku `BFilePanel`, Motif
`XmFileSelectionBox`, XView `File_chooser`, WINGs
`WMOpenPanel`/`WMSavePanel`. GEM uses the SDK extended open/save/directory selectors, with SDK-owned
placement and modal interaction. Athena presents
a browser made entirely from Athena widgets, with modal input grabs.
SDL2 consistently presents Native's themed C++ filesystem browser for open, save, and
folder modes, then restores its owner after either result.

Some selectors expose fewer options. Athena, SDL2, Motif, XView, WINGs,
and GEM return one path even when multiple selection was requested. AppKit
and Haiku keep their standard overwrite safeguards even if confirmation was
disabled. These are conservative native degradations, not separate public
behavior.

## Layout ownership and geometry

A window owns its installed layout manager through a unique pointer. The
layout manager observes the window's non-owning child list and assigns child
bounds.

Portable geometry is always cached. Calling `set_position()`,
`set_dimensions()`, or `set_bounds()` updates that cache and applies it to a
created native resource. Dimension changes relayout children.

When the user or toolkit resizes a window, the backend calls
`on_native_resize()`. That updates cached dimensions and runs layout without
sending the same resize request back to the toolkit. Native move notifications
follow the same no-echo rule.

Keyboard focus is also a window-level native notification. A backend calls
`on_native_focus()` on the `wnd` it already recovered from the event instead
of enumerating focusable subclasses. Plain windows cache input focus and cancel pointer/keyboard sessions on loss;
painted controls additionally repaint the transition through `custom_control`.
When focus moves from the root to a child, cancellation of the old focus runs
before the root pointer state is reactivated. This preserves relative motion
for the newly focused child; actual root deactivation still suppresses it.

Windows distinguishes top-level activation (`WM_ACTIVATE`) from keyboard-focus
transfers (`WM_KILLFOCUS`) into stock child controls. A child focus transfer
keeps the root pointer state active; real deactivation cancels it. Stock
controls do not route their focus messages through the library window
procedure, so the parent resolves the destination control during transfer.
Forwarded `WM_SETCURSOR` messages resume hover for stock controls that consume
their own `WM_MOUSEMOVE`; a lifetime guard handles closure from hover callbacks.
This preserves editor I-beam and explicit cursor selection after a control
receives focus.

## Mouse cursors

AppKit windows enable ordinary mouse-moved events. Their tracking callback
forwards window-space motion to the shared window input path independently
of which child owns the cursor, so window rulers receive pointer positions
without a drag. Cursor callbacks may replace their own tracking target;
the motion handler retains that target until dispatch completes.

AppKit pointer tracking checks the deepest hit view before setting a cursor.
An ancestor's overlapping tracking area cannot replace a text field's I-beam
or a split divider's hover cursor. `hitTest:` receives coordinates in the
superview's space, including during immediate cursor refresh after geometry
changes.

`mouse_cursor` names eight portable pointer policies: `arrow` for ordinary
pointing, `ibeam` for text, `crosshair` for precision drawing, horizontal and
vertical resize cursors, both diagonal resize cursors, and client-scoped `hidden`. A window defaults
to `arrow`; `text_edit` and `code_edit` default to `ibeam`.

`set_cursor()` follows the normal cached-property contract. Calling it before
creation records the choice, while calling it on a created window immediately
updates the native pointer shape. `get_cursor()` always reports the cached
choice:

```cpp
canvas.set_cursor(native::mouse_cursor::crosshair);
splitter.set_cursor(native::mouse_cursor::resize_horizontal);
corner.set_cursor(
    native::mouse_cursor::resize_northwest_southeast);
```

A control that owns chrome needs more than one shape inside one window. That is
what `get_cursor_at()` is for: it takes a window-local point and returns the
cached policy inside an eligible client, otherwise arrow. Derived controls can
override that positional policy. `canvas` does, so a crosshair
selected for a drawing surface stops at the viewport and its scrollbars and
rulers keep the arrow. A backend that resolves the pointer shape by position —
SDL2, GEMix, and the Win32 `WM_SETCURSOR` path — calls it with the point made
local to the window it found. Native-child adapters refresh cursor attributes
on pointer crossings/motion and live property changes so hidden policy stops
at client edges.

Native-widget backends assign the matching system cursor to the window or
view. SDL2 and GEMix have one toolkit cursor shared by an emulated window tree,
so their event dispatchers select the cursor belonging to the deepest visible
child under the pointer. No native cursor handle enters the public class.
When a toolkit has no matching directional system cursor, the backend uses
its documented precision-pointer fallback; GEMix uses a thin crosshair for all
four resize directions, while macOS uses a crosshair for the two diagonals.

A notification that repeats the cached dimensions is ignored. Several backends
report geometry through a single event that also covers moves, so without this
a window would arrange its children every time it was dragged.

A layout pass never re-enters itself. A backend may report the size it granted
from inside the call that applied it, and geometry management in some toolkits
resizes a parent when a child changes size. Requests that arrive while a pass
runs are dropped, so applying geometry and arranging children is one pass
against the size the toolkit granted, rather than two against different ones.

A backend reports the client size its window really has once that window and
its menu exist. Where a menu bar or similar furniture sits above the client
area, the client is smaller than the window the toolkit created, and the first
arrangement has to use the smaller size to match what the backend renders.

### Where the layout region comes from

The rectangle a layout manager receives is not the window's bounds. It is
derived in two steps, and both are on `wnd` so every window type gets the same
answer:

```text
_bounds                       the window's own rectangle
   |
   v  get_chrome_bounds()     protected virtual; the base returns the
   |                          complete bounds, so a plain window
   |                          reserves nothing for itself
   v  reserve_non_client()    subtract every visible non-client extent
   |
   v  get_client_bounds()     the region layout managers receive
```

`get_chrome_bounds()` exists for controls that own permanent edge furniture of
their own rather than through a `non_client` element. `canvas` overrides it to
reserve its scrollbars. Because non-client strips are placed inside the same
chrome rectangle, a ruler attached to a canvas stops at the scrollbar instead
of running under it, and neither the client area nor the strip geometry needs
a second, control-specific rule.

Most windows never touch this. A control only overrides `get_chrome_bounds()`
when it draws something at its own edge that is not an application-owned
`non_client` object.

## Invalidation and painting boundary

`invalidate()` asks the backend to schedule a repaint of all or part of the
client area. It does not paint immediately and does not emit `on_wnd_paint`
itself. The backend later receives a native paint event and performs the paint
flow described in [Window Painting](PATTERNS-PAINTING.md).

This separation allows native event coalescing and ensures drawing happens
with the correct native context and clip.

## Adding a window type

A new public `wnd` subclass is not complete when only its shared declaration
exists. Every supported backend must implement the same lifecycle and public
behavior.

The implementation checklist is:

1. Add portable properties, cached state, and public signals.
2. Implement shared validation and cache behavior.
3. Implement `create_native()`, cached-property application including
   `apply_cursor()`, `show_native()`, and `destroy_native()` in every backend.
4. Add and remove native bindings at the correct lifecycle points.
5. Translate native events to public Native event types.
6. Support invalidation, painting, and graphics cleanup where applicable.
7. Add build coverage for every backend and runtime coverage where available.

Platform differences are expected below the public API. They must not produce
different public lifecycle or ownership rules.

## Selectable outer edges

`wnd::set_border_sides()` accepts any combination of `border_sides::top`,
`right`, `bottom`, and `left`; the default is `all`. This affects a control's
existing outer border. Bare panels and canvases remain bare, internal
separators and indicators keep their semantics, and native shell decorations
remain owned by the window manager. Changes invalidate the control and notify
its protected `on_border_sides_changed()` hook (which defaults to a geometry
refresh). Native adapters reapply masks after creation, showing, and resizing.
Mac stock buttons keep their native rounded bezel for every edge mask;
borderless read-only Mac text fields/views use transparent native text on
their containing page's background.

Mac rounded-button edge masks use the intrinsic native control height and
AppKit alignment rectangle rather than trimming the outer view margin.
The same clip applies to native painting and layer composition, so disabling
an edge removes the inset bezel while retaining AppKit's rounded drawing.

A toolbar's private canvas is a child for lifetime and input, but does not
enter the window's ordinary layout manager. Its owning `non_client` controls
its bounds. Multiple bars share the same edge reservation machinery as rulers
and status bars.

An extent, edge, or visibility change synchronizes every attached non-client
strip before relayout and the created owner’s `on_bounds_changed()` hook.
Top/bottom toolbars span the chrome width; side toolbars stop between the
horizontal reservations. The image-size setter grows and shrinks its strip
while preserving padding. Attach/detach updates neighboring resources without
calling an owner override during a non-client constructor/destructor.

A titleless owned window (`get_native_title_visible() == false`) provides the
host for custom property dropdowns; it can still focus native text controls.

## Physical input and receiver generations

`on_native_key()` pairs presses/repeats/releases in peer state and returns
consumption from `on_key`. `on_native_key_reset()` cancels a nonempty held
session before notifying `on_key_reset`. Plain windows receive real focus
transitions; derived focus handlers call `wnd::on_native_focus()`.

SDL resolves logical control focus; X11 adapters translate XKB position
names, Windows normalizes scan and extended bits, AppKit uses physical virtual
keys and sided modifier transitions, and Haiku uses raw key positions.
Focused controls keep their text/navigation paths. Input does not bubble
unconditionally into emulator parents. GEM AES currently has no complete
physical stream; test `app::get_physical_keyboard_supported()`.

Resource destruction invalidates the window's portable lifetime token before
reset callbacks and peer teardown. Recreation creates a new generation;
`ui_dispatch_scope` endpoints for the previous generation remain closed.
Service state is independent of the window peer. See
[Background services](PATTERNS-BACKGROUND-SERVICES.md) for queue and shutdown
ownership.

Window destruction ignores reentrant `destroy()` calls while teardown is
in progress, including calls from input-cancellation handlers. Failed native
creation invalidates its window generation before releasing the peer.

## Pointer ownership and cancellation

`hidden` is an appended cursor enum value. The base `get_cursor_at()` now
returns the cached choice inside an enabled client and arrow outside or over
non-client strips. Backend resolution additionally checks visibility, focus
activity and client eligibility. Canvas chrome keeps arrow; a shader view uses
the same drawing-leaf input route and does not distort mouse coordinates.

Peer-owned mouse state holds hover, held buttons and absolute motion baseline.
The application router has one weak hover target and one weak public capture
lease, using existing resource lifetime tokens. It clears old hover before
leave and revalidates the proposed next generation before entry. Callbacks may
destroy either target. Capture delivery does not fabricate inside state.

Public virtual enter/leave/cancel/motion hooks update caches before their
signals. Relative events never emit the legacy absolute signal. Absolute
compatibility events retain the existing integer coordinate stream. Private
canvas gestures continue outside; genuine focus/menu/modal loss resets both
portable button state and scrollbar gesture state without fake releases.

`mouse_capture` uses `get_active()` and UI-thread RAII release. Acquisition is
exclusive, focus-dependent and capability-checked, with atomic failure and no
silent stealing. Normal release is distinct from unexpected loss. Teardown
invalidates tokens and restores backend capture/cursor state without notifying
a dying object. See the [input tutorial](../programming-native/02-PAINTING-AND-INPUT.md)
for mode support and the release gesture applications must provide.

Haiku cursor resources belong to each window peer. Cursor changes synchronize
with the native view before releasing the previous cursor; teardown releases
these resources while the app-server connection is still valid. Keeping native
cursors in process-static objects would make their destructors run too late.


The callback lifetime and creation rollback regressions are recorded in
[ADJUST.md](../../ADJUST.md), A01/A18. Source repairs are shared across backends;
target verification is reported separately in the feature matrix.

### GTK Wayland window composition

The GTK and elementary adapters keep a drawing area below a fixed child
host in a `GtkOverlay`. The fixed host participates in native pointer
picking, including nested panel children, but not in overlay measurement.
Its current child bounds are allocations, not minimum sizes for the containing
window. Measuring a client-filling sidebar would turn every enlarged height
into a new minimum and prevent shrinking. Oversized children are clipped to
the overlay viewport. Top-level default geometry
adds the measured header/menu height to the requested drawing-client height;
resize notifications still report the drawing region. Background input
controllers target the fixed host itself and leave native descendant controls
to GTK. The same arrangement is used for panel/canvas child hosting.

GTK peers own a reference to their root widget independently of its native
parent. A synchronous input-reset callback can close the parent before a
child's pending destruction reaches native removal; the child reference keeps
that resource valid. Teardown clears the peer's widget and callback binding
before removal, transfers the reference locally across callbacks, then releases
it after GTK removal. The native parent is also retained across unparenting,
which can synchronously close its window through unmap/focus callbacks. This
keeps both sides valid without changing portable destruction ordering.

AppKit content views and delegates retain weak resource-generation tokens.
Queued drawing/input/window callbacks from a closed or replaced generation
return before dereferencing their borrowed C++ owner. The native view may
outlive the C++ window or its resource during AppKit's deferred work.

Starting a modal show session calls the existing owner-centering operation,
so a newly shown modal centers over its owner's current bounds. Win32 common
file dialogs and message boxes center on activation within their native modal
call. Haiku file panels and alerts center after their native geometry is ready.
GTK Wayland supplies the transient/modal owner to the compositor, which owns
top-level placement; absolute desktop coordinates cannot be forced there.


### Athena allocation queries

Native's Athena Form subclass positions children according to portable layout.
Its geometry query accepts an intended nonzero allocation, including smaller
sizes, instead of inheriting Form's cached preferred size. This keeps a
previously enlarged nested-grid window from negotiating its old allocation
back into a shrink request. Native still owns the actual child layout and
split-pane minimum policies; the Xt host does not add a second size policy.

OPEN LOOK structural Panels are native Frame siblings. Showing a parent page
restacks its visible semantic descendants above it, in depth order, so a
picker created during the page's create callback stays visible after the page
maps. This is toolkit-local stacking adaptation; public parent/child ownership
and geometry are unchanged. WINGs forwards top-level native focus changes and
restores its already-focused native child, preserving editor caret/input state.
Its text views retain the configured I-beam even when created away from the
pointer; pointer-dependent custom cursor resources remain peer-owned.

## Repeated geometry and desktop activation

`set_bounds()` compares constrained geometry with the cached bounds before
applying native geometry or running bounds-change hooks. Repeating the same
rectangle does not resize a shader surface or clear its history. Likewise,
`app_wnd::set_title()` skips an unchanged title. Explicit invalidation remains
the way to request a repaint without changing geometry.

AppKit activation selects the key window's menu, walking its owner chain when
it has no menu. Attaching a background modeless window does not take over the
menu bar. The first AppKit submenu is the application menu with Cmd+Q; File
and other application-defined menus follow it. Windows accelerator lookup
uses the message's top-level window and its owner chain, and accepts both
menu-click and accelerator `WM_COMMAND` notifications.

X11-family adapters publish UTF-8 EWMH titles and converted ICCCM text for
classic window managers. Titles (`WM_NAME`) and icon names (`WM_ICON_NAME`)
are published separately by `x_window_title.*`; see
[Icon text](#icon-text). Xt/WINGs initialize their character locale before
converting titles; the desktop's fonts still determine available glyphs.
When the process locale cannot represent every character as ICCCM text,
the adapter publishes the exact bytes as `UTF8_STRING` instead of a lossy
replacement.

## Top-level window icons

`app_wnd::set_icon()` caches a `std::shared_ptr<const img>`, so one decoded
image can serve several windows and toolbar items without copying pixels.
Assigning the same pointer does nothing; assigning null restores the
backend default. Each backend's `create_native()` applies a cached icon in
the same creation transaction as the title, and the virtual `apply_icon()`
updates a created window. `file_dialog` overrides the hook with a no-op,
because system panels own their own chrome.

Native window systems want square icons at sizes of their own choosing.
The internal `detail::fit_window_icon()` scales the application image into a
transparent square without distortion. Whole-number enlargement keeps hard
pixel edges; other scales sample linearly. Each adapter asks for the sizes
it needs:

| Backend | Native path | Sizes | Resource owner |
| --- | --- | --- | --- |
| Win32 | `WM_SETICON` big and small alpha `HICON`s | `SM_CXICON`, `SM_CXSMICON` | Window peer |
| SDL2 | `SDL_SetWindowIcon` | Source edge, 16 to 256 | SDL copies at once |
| X11/Athena, Motif | Xt `iconPixmap`/`iconMask` plus `_NET_WM_ICON` | 48; EWMH 16 to 128 | Window peer pixmaps |
| OPEN LOOK | XView `ICON` window through `FRAME_ICON` plus `_NET_WM_ICON` | 64 | Window peer; destroyed after the frame |
| Window Maker | WINGs miniwindow pixmap plus `_NET_WM_ICON` | 64 | WINGs retains the pixmap |
| AppKit | Main window sets `applicationIconImage` | Source edge, 16 to 1024 | AppKit |
| GTK Wayland/elementary, Haiku | None; the image is cached | — | — |
| GEMix | Main window writes a missing desktop program icon, `icons/<stem>.rsc` | 32×32 monochrome `.rsc` | File in the first GEM resource root |

ICCCM sizes are each toolkit's conventional edge. A manager's `WM_ICON_SIZE`
lists acceptable ranges rather than a preference, so it only moves that edge
into the nearest range. olwm, for example, accepts 1 to 160 pixels and so
receives 64.

The X11-family toolkits share `x_window_icon.*` for EWMH ARGB publication and
ICCCM pixmap conversion. A TrueColor default visual receives a colour pixmap
built from the visual's channel masks. Every other visual, including the
monochrome X11 debug display, receives a dithered depth-1 bitmap. The
depth-1 mask keeps pixels with alpha of 128 or more. Athena and Motif also
share `xt_shell_icon.*`, which sets the WMShell resources before
realization. It publishes EWMH data once the shell has an X window.

Some toolkit icon paths need explicit handling:

- Clearing an Xt resource leaves the hint flag set on a `None` pixmap.
- WINGs leaves a released pixmap in `WM_HINTS` when its miniwindow pixmap is
  removed, and replaces a pixmap only after it has been cleared.
- XView frames destroy only their own default icon.

Native therefore removes stale ICCCM hints itself, and destroys OPEN LOOK icon
objects after the posted frame destruction. Haiku and GEM windows have no
icon at all.

The GEMix desktop looks up a program's icon by executable name, as
`icons/<stem>.rsc` on the GEM resource path. The stem is the executable's
leaf name without its extension. On GEMix, applying the main window's icon
publishes that file when it is missing (`toolkits/gemix/program_icon.*`):

1. The target folder is `$GEM_RESOURCE_DIR/icons`. When that variable is
   unset, it is `$XDG_DATA_HOME/gem/icons`, by default
   `~/.local/share/gem/icons`. These are the first places the desktop
   searches.
2. An existing file is kept, so installed or hand-made icons win.
3. The image is fitted into 32×32 pixels and encoded with the SDK `resgen`
   pixel rule: alpha below 32 is transparent, and a visible pixel with any
   channel below 224 is black.
4. The resource uses the GEMix host layout: an `RSHDR` with one `ICONBLK`
   using 64-bit offsets, one free string, the mask and data planes, and an
   uppercase label.
5. The file is written under a temporary name and then renamed.
6. Every failure, such as a read-only installation, is swallowed, and the
   application continues.

For the gear tile, the encoder produces the same bytes as `resgen`. Owned
windows never publish a program icon. Installations that prefer packaged
icons can generate them at build time; see
[GEMix program icons](../programming-native/12-BUILDING-AND-DISTRIBUTING.md#program-icon). GTK 4.14 can name only themed icons, and Wayland compositors
take a window's icon from the desktop entry that matches its application ID.

### Icon text

Classic desktops label an iconified window. `app_wnd::set_icon_text()`
caches that label apart from the title; empty text, the default, follows the
title. The private `get_effective_icon_text()` resolves the two, and the
virtual `apply_icon_text()` publishes it. `set_title()` calls
`apply_icon_text()` as well while the icon text is empty, so a following
label never goes stale. Each `create_native()` applies the effective text, and
toolkits that rewrite properties at realization apply it again afterwards,
beside the title.

| Backend | Native path |
| --- | --- |
| X11/Athena, Motif | Xt `iconName` resource, then UTF-8 `WM_ICON_NAME` and `_NET_WM_ICON_NAME` once realized |
| OPEN LOOK | XView `ICON_LABEL` on the frame's custom or default icon, then the UTF-8 properties |
| Window Maker | `WMSetWindowMiniwindowTitle`, then the UTF-8 properties |
| AppKit | `NSWindow.miniwindowTitle` |
| Win32, SDL2, GTK Wayland/elementary, Haiku, GEM | None; the text is cached |

XView clients paint their own icon labels and tell olwm not to draw
`WM_ICON_NAME`. XView paints the label into a one-line strip at the bottom
of the 64-pixel icon window. A custom image is therefore fitted into the
square above that strip, which is the font's line height plus three pixels.
It is recomposed when the label appears or disappears. The XView default
icon is labelled in place. Setting `ICON_LABEL` also writes a Latin-1
`WM_ICON_NAME`, so the adapter then republishes the UTF-8 forms.
`FRAME_LABEL` writes only `WM_NAME`, so title changes cannot overwrite the
icon name.

XView has two label-lifetime defects. Its icon destructor never frees the
label, and a null `XV_LABEL` frees the string without clearing the pointer
that the next repaint reads. Native therefore passes empty text instead of
null. Before an icon is destroyed, it frees the label through
`xview_private/icon_impl.h` and clears the pointer. This covers an icon
being replaced, a default icon replaced by `FRAME_ICON` and a frame being
destroyed.

WINGs converts its miniwindow title through the locale, so Window Maker
republishes the UTF-8 forms as it does for titles.

Win32 taskbar buttons, Haiku's Deskbar and GTK shells label minimized
windows with the title. SDL2 publishes its title as the icon name and has
no separate call. GEM AES windows have no icon, and the GEMix desktop labels
a program icon with its file name.

### GEM modeless menu ownership

Native treats only a positive `menu_bar()` result as success. A rejected
installation reports the status and menu size to standard error and leaves
the previous menu installed. Failed removal also retains its installed flag;
destruction reports failure and removes the deceased owner's routing state.
The libgem/gemd SDK uses protocol 3 with up to 256 objects and strings; deploy
matching clients and server together. Larger trees and labels over 63 bytes
are rejected explicitly. Native keeps standard AES menus and command IDs.


GEM's desktop menu follows the active application window. Showing or topping
a modeless window installs its menu; returning to the main window restores
that menu. A window without its own menu inherits its owner's menu. Building
a background window's menu does not take desktop ownership. Menu selections
route through the installed owner rather than always through `app::main_wnd()`.
Closing the active child restores the remaining window's menu and clears
held input through the existing peer reset path.

Haiku top-level `set_dimensions()` and `set_bounds()` preserve the requested
client size by adding the current BeAPI menu extent to the native frame.
Repeated size requests do not shrink the client by one menu height each time.


## Non-client gesture cancellation

`wnd` forwards mouse cancellation and native destruction to each attached
strip's silent `pointer_cancel()` hook. Hiding a strip or moving it to a
different edge also cancels its gesture. This prevents a ruler drag from
resuming after focus loss or recreation. Ordinary marker release stores the
final snapped position before emitting completion. These shared contracts are
exercised by `native_ruler_toolbar_tests` on the selected backend.


Athena publishes its actual drawing-widget size immediately after realization,
because an initially correct native allocation may generate no ConfigureNotify.
The top-level Form also fits the drawing child below the menu during initial
management and constraint changes, not only resize callbacks.
This accounts for the menu before the first child/chrome arrangement and keeps
bottom status text inside the visible client area. The menu runtime fixture
compares reported dimensions with the realized native widget and checks that
its lower edge stays inside the parent.

## Explicit keyboard traversal

Every `wnd` exposes `set_tab_order(unsigned)` and `get_tab_order()`. Zero is
the default and excludes the control from keyboard traversal. Positive orders
are sorted within the current top-level window, including nested containers;
equal orders use depth-first child attachment order. Tab advances, Shift+Tab
reverses, and both wrap. Uncreated, hidden, disabled and inactive tab-page
subtrees are excluded. The order can change before or after creation.

Traversal starts at the first (or last for Shift+Tab) eligible stop when the
current control has no order. An internal editor uses its enclosing control's
stop when one exists. With no eligible stops, focus stays put. Traversal keys
are consumed before native widget defaults and `on_key`; Ctrl, Alt and Meta
chords remain available to the control. `wnd::focus()` explicitly focuses a
created, visible, enabled control subject to native focus eligibility. The
protected `focus_native()` hook changes the actual toolkit keyboard target.
OPEN LOOK buttons, checks, radios, lists and choice-stack controls are eligible
only with a positive tab order; zero-order toolbar controls and menu buttons
never acquire the native focus arrow. Text editors, including editable combo
fields, retain their ordinary caret. Editable combos focus their text item,
not their menu arrow. Picker focus redirects to that editor while the inner
combo keeps tab order zero; traversal uses the enclosing picker's explicit
order, so there is exactly one stop per picker.
An optional peer-owned tab-order binding synchronizes eligibility on live
changes and releases an ineligible native caret. Other backends install no
such binding and retain their existing programmatic-focus behavior.

On OPEN LOOK, opening an owned window focuses its first eligible positive
tab-order control after the window manager maps it. Hidden, disabled and
uncreated controls are skipped. Reopening repeats this selection; showing
an already-visible window preserves its current focus. With no eligible
tab stops, focus is unchanged. Other backends retain their existing behavior.

Application canvases with tab order zero retain Tab and Shift+Tab as
application input (for example spreadsheet navigation). Give a canvas a
positive tab order to opt it into form traversal.

Single-line `text_edit` has `set_enter_as_tab(bool)` and `get_enter_as_tab()`;
the default is true. Enter and keypad Enter use the same traversal, with Shift
reversing direction. Setting false restores the editor's normal Enter behavior.
Multiline text and source editors retain Enter for editing. Tab traversal never
inserts a tab or newline into text.

Picker focus uses a private peer-owned `focus_redirect` callback. Native
adapters focus their actual date/time widget; composed adapters focus the
private field. The outer picker keeps the public tab order, so traversal
climbs from that private field to the enclosing stop.

X11-family focus dispatch checks the current native focus ancestry before
cancelling a subtree on `FocusOut`. Moving focus into a child, or receiving an
old focus notification after that child gained focus, preserves an active
table-divider capture. A real move outside the subtree still cancels input.

OPEN LOOK buttons, choices, lists and text items clear their callback bindings
before queuing destruction on the same application-post queue as collection
Panels and frames. Child cleanup therefore precedes parent-frame cleanup;
it no longer mixes notifier-safe item destruction with separately posted
parent destruction. The table lifecycle regression includes native controls,
both table modes, a real scrollbar click and a WM close before owner repaint.
Before retiring any children, frame teardown hides XView’s shared focus
indicator and reparents it to its frame. Otherwise a focused Panel’s native
destructor can request `FRAME_NEXT_PANE` through an already-destroyed editor,
stalling closure after controls have disappeared.
