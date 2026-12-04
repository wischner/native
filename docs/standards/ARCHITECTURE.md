# Architectural Standards

This document defines the current architectural requirements for the native
library. It is intentionally incomplete and will be extended as the
architecture evolves.

Detailed explanations and examples are available in
[The Book of Native](../manuals/BOOK-OF-NATIVE.md).

## 1. Code Structure

Native is a modern C++20 library. Applications using the library must never be
exposed to platform-specific implementation code. They use a consistent C++
API whose behavior does not depend on the selected backend.

The basic code-structure rules are:

- Keep the pure C++ public frontend separate from platform-specific backends.
- Including `<native.h>` must be sufficient to make the complete public API
  available.
- Place all library implementation code under `lib/native/`.
- Keep class declarations in headers and class implementations in source files.
- Implement library-owned path manipulation, traversal, metadata, rename,
  and removal with C++20 `std::filesystem`. Read and write file contents with
  standard C++ streams. Do not use direct POSIX or C filesystem calls, shell
  command construction, or OS-specific helpers where the standard library
  provides the operation. Public values that identify filesystem entries use
  `std::filesystem::path`; filename patterns, extensions, and labels remain
  text. Descriptor, process, signal, and terminal work continues to use POSIX
  interfaces. Native window, control, standard-panel, system-icon, and
  known-folder APIs remain permitted inside their platform or toolkit layer
  because the C++ standard library has no equivalent.
- When necessary, implement a class across three levels:
  - Place behavior shared by all platforms in `lib/native/`.
  - Place operating-system-specific behavior in
    `lib/native/platforms/<platform>/`.
  - Place behavior specific to a toolkit on a particular platform in
    `lib/native/toolkits/<toolkit>/`.

Geometry stores signed 16-bit coordinates and unsigned 16-bit dimensions.
Rectangle x2()/y2() return std::int32_t so endpoint addition cannot narrow;
containment/intersection widen intermediate calculations, and line cross-products
use std::int64_t. Consumers must rebuild after the endpoint return-type change.

### GTK Wayland toolkit sharing

The `wayland` toolkit owns the GTK 4.14/GDK Wayland adapter and Cairo/Pango
rendering. The separate `elementary` toolkit selects it and adds Granite 7
through its C ABI. Shared code must not acquire an X11 fallback. Native controls
remain GTK/Granite widgets, while portable model values and native peers retain
the ordinary ownership boundary. Wayland compositor placement and unavailable
capture capabilities must remain explicit rather than emulated with X APIs.


## 2. Native Bindings

Public C++ classes must not contain native types, even in private members. To
associate a public C++ object with one or more native resources, use an
internal binding that is never exposed outside the library.

Every created `wnd` owns one opaque `detail::wnd_peer`. The peer routes common
geometry, visibility, and invalidation operations and owns typed backend state
without placing a toolkit type in a public header. Object-to-state lookups use
the stateless internal `detail::peer_bindings` adapter and therefore require no
process-wide object-to-state registry.

The `native::bindings<A, B>` class remains the bidirectional mapping for a
native callback handle or resource identifier that must recover a library
object.

Typical mappings include:

- A native window handle and its `native::wnd *` object.
- A font or menu identifier and its backend resource.

This lets the backend:

- Find the `wnd` that owns a native event.
- Find a callback-facing native handle associated with a given `wnd` when the
  backend cannot retain that handle in peer state.
- Map non-window resource identifiers without exposing toolkit types.

Declare callback-facing bindings in a private `globals.h` file and define them
in the corresponding `globals.cpp` file. Place them in the platform namespace
when a platform does not use a toolkit. When it does, place them in a nested
`platform::toolkit` namespace. Do not add one `native::bindings` instance per
control type; state that belongs to one window belongs to its peer.

Example:

~~~cpp
namespace windows
{
    native::bindings<HWND, native::wnd *> wnd_bindings;
    native::bindings<HFONT, native::font *> font_bindings;
}

namespace linux::x11
{
    native::bindings<Window, native::wnd *> wnd_bindings;
}
~~~

Place any backend-wide native helper functions or shared native structures in
these same files and namespace.

## 3. Signals

Use `native::signal` for public event notifications. Signal arguments must use
public Native types, never platform or toolkit types. Use `signal<>` for events
without arguments and a public event structure for related values.

~~~cpp
signal<point> on_move;
int connection = on_move.connect(this, &window::handle_move);
on_move.emit(point(x, y));
on_move.disconnect(connection);
~~~

Handlers must match the signal arguments and return `bool`: `true` consumes the
event; `false` continues delivery. Dispatch is synchronous and newest-first.
`connect()` returns an identifier local to that signal; use `disconnect()` or
`disconnect_all()` to remove handlers.

`connect_scoped()` returns a move-only `native::connection`. The handle
disconnects its slot when destroyed and may safely outlive the signal; call
`release()` only when the receiver's lifetime is managed another way and the
slot must remain connected. Prefer scoped connections for callbacks that
capture an object or bind one of its member functions.

Member connections do not own their receiver, which must outlive the
connection. Do not modify a signal's connections during its emission. Use UI
signals on the UI thread unless access is externally synchronized.

Backends translate native event data to public Native types and call the
control's corresponding virtual `on_native_*` entry point. They must not emit
a control signal directly. The base virtual method validates and updates the
portable cache before emitting the public signal. A derived control may
override the entry point to add behavior and call the base implementation to
retain the normal state transition and notification. Internal semantic events
that are not direct toolkit callbacks follow the same template-method pattern
through a protected virtual hook. An optional signal initializer may defer
event-source setup; it runs once before the first `connect()` or `emit()`.

Keyboard focus follows the same route: backends call `wnd::on_native_focus()`
without switching on the public control type. The `wnd` default maintains the shared input focus;
`custom_control` caches focus and invalidates, and specialized controls may
extend that behavior.

### Physical input and consumption

`signal::emit_consumed()` reports a newest-first handler's `true` result;
`emit()` retains its void signature and ignores that result. Connection
mutation during emission is safe: removed slots are skipped and new slots wait
for the next emission. The current callable and dispatch state stay alive;
destroying the signal owner stops remaining subscribers. Callers separately
validate their resource generation before continuing after dispatch.

`wnd::on_native_key(key_event)` returns consumption and updates peer-owned
held positions before emitting `on_key`. Physical positions refer to a US
reference keyboard; they are not text or backend numeric codes. Repeated
presses and releases require a paired delivered press. `on_native_key_reset()`
clears bookkeeping before emitting `on_key_reset`, once for nonempty held
state. Focus loss, modal/panel entry, menu commands, pointer transfer and
resource destruction cancel held input. Derived focus hooks call the base.
Focused editor text and composition paths remain separate. Unclaimed keys
go to their actual input target, without automatic parent bubbling.

`canvas::on_text_input` and `canvas::on_native_text_input()` are the composed
text path for application-drawn editors: shift state, dead keys and the
keyboard layout are already resolved, and the value is UTF-8. It never replaces
`on_key`, which keeps reporting positions, and a canvas receives both.
Every backend routes unconsumed presses here. X11-family backends share
`dispatch_x_keyboard`, which composes through an input context with
`Xutf8LookupString`, so dead keys and non-Latin-1 layouts work. GEM key packets
carry translated ASCII only, so GEM text is limited to ASCII until the SDK
reports more.

`canvas::focus()` gives a canvas the keyboard programmatically, as a click would.
On backends where keys arrive at the top-level window, a focused canvas receives
them through `input_target`.

`canvas` fills `mouse_event::clicks` and `mouse_event::modifiers` in shared code
for every backend: presses within 500ms and 4 pixels count as one gesture, and
modifiers come from the canvas's held keys.

`app::get_physical_keyboard_supported()` reports adapter availability.
GEMix enables this adapter only with the optional `gem/input.h` SDK extension
and matching GEM libraries/server. It requests real USB-position press/release
packets and resets held input on queue overflow or focus transfer. Standard
AES-only SDKs still report false. Never synthesize timed releases or infer
held-key parity from AES key-down packets.

Haiku uses several native loopers within one serialized UI domain. Its common
recursive gate protects portable state and signals across window callbacks and
posted delivery. Acquire the gate before native looper locks, and release it
before a native quit path that can terminate a thread without C++ unwinding.
Application workers still communicate only through posted/scoped deliveries.

## 4. Setters and Getters

Expose mutable properties through `set_<property>(value)` and
`get_<property>()`. Getters must be `const`. Setters should return a reference
to the object when chaining is useful.

~~~cpp
const std::string &get_title() const;
app_wnd &set_title(const std::string &title);
~~~

Keep the property in portable class state. A setter must validate and cache the
new value whether or not its native resource exists. If it exists, update it
immediately; otherwise, `create()` must apply the cached value. A getter returns
the cached value without exposing or querying native types. Use a separate
backend notification to update cached state after native-originated changes and
avoid sending the change back to the backend.

`wnd::set_bounds()` with unchanged constrained geometry,
`app_wnd::set_title()` and `app_wnd::set_icon_text()` with unchanged text and
`app_wnd::set_icon()` with the same shared image are no-ops.
`main_menu::set_checked()` also skips an unchanged check. Repeated layout updates
must not discard shader history merely because the same bounds were assigned.

## 5. Windows

`wnd` is the portable base class for top-level windows and controls. It contains
only behavior and state common to all windows: bounds, parent and children,
layout, mouse cursor, graphics access, invalidation, lifecycle operations, and
signals.
Derived types add only their specific properties and events. Native handles and
backend graphics state belong in the internal peer or callback-facing
bindings, never in public window classes.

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
never acquire the native focus arrow. Text editors retain their ordinary caret.
An optional peer-owned tab-order binding synchronizes eligibility on live
changes and releases an ineligible native caret. Other backends install no
such binding and retain their existing programmatic-focus behavior.

Application canvases with tab order zero retain Tab and Shift+Tab as
application input (for example spreadsheet navigation). Give a canvas a
positive tab order to opt it into form traversal.

Single-line `text_edit` has `set_enter_as_tab(bool)` and `get_enter_as_tab()`;
the default is true. Enter and keypad Enter use the same traversal, with Shift
reversing direction. Setting false restores the editor's normal Enter behavior.
Multiline text and source editors retain Enter for editing. Tab traversal never
inserts a tab or newline into text.

Window lifecycle must follow these rules:

- Construction records portable state but does not create native resources.
- `create()`, `show()`, `destroy()`, and `invalidate()` are mutating,
  non-`const` operations.
- Public `create()`, `show()`, and `destroy()` are non-virtual template
  methods. Backends implement only `create_native()`, `show_native()`, and
  `destroy_native()`.
- `create()` is idempotent, validates the parent once, establishes the backend
  resource, applies the cached cursor, marks it created, and emits
  `on_wnd_create` once per creation. A failed backend hook restores the
  uncreated state. Shared peer, lifetime and input allocations are part of
  the same rollback transaction; a failed creation must permit retry.
- `on_destroy_completed()` runs once after native teardown and peer release.
  Completion may delete or recreate the C++ window; no caller may then use
  its previous generation. Modal completion signals use this boundary.
- Callback continuations capture an opaque object/resource generation before
  dispatch and check it without dereferencing the owner afterward. Paint must
  stop when that generation ends; borrowed graphics-state guards skip restoring
  a destroyed drawer. Signal-owner destruction stops remaining subscribers.
  Bridges whose native callbacks can outlive a resource retain weak generation
  tokens and check them before dereferencing their borrowed C++ owner. AppKit
  content views and window delegates follow this rule for delayed callbacks.
- After that notification, a still-created window synchronizes internal
  non-client resources independently of whether a public handler consumed
  the signal. Toolbar children must exist before painting begins.
- A child requires an assigned, created parent before it can be created.
- `show()` requires a created resource and makes `get_visible()` true only
  after the backend hook succeeds. A synchronous system panel may accept or
  cancel and destroy its logical resource inside that hook; in that case
  `show()` returns with both created and visible state false and must not apply
  any more backend state to the completed resource.
- `destroy()` is idempotent and releases native resources and bindings.
- Backend-owned drawing resources must be released before the native window
  or surface they target. In particular, SDL renderers are destroyed before
  their `SDL_Window`; process-wide SDL shutdown belongs to the application
  loop, never to a closing modeless window.
- An accepted window-manager close request must converge on `destroy()`, not
  merely hide or dismiss the native resource. A later `create()`/`show()`
  therefore starts a complete new native lifecycle on every backend.

Owned titleless windows honor `get_native_title_visible() == false` while
retaining input focus for their native child editors. They host custom
property dropdown content without window-manager title furniture.
GEMix reserves and paints the same four-pixel dialog enclosure for modal and
titleless modeless hosts; client painting and input exclude every frame edge.

`app_wnd::request_close()` is the application-level close policy hook. Its
default calls `destroy()`; an override may leave the resource alive while
asking about unsaved edits and call `destroy()` only after acceptance.
Every desktop adapter routes native window close requests through this hook
and keeps its loop active while the main resource remains created. SDL2 also
routes application quit requests through it. Explicit destruction remains the
unconditional resource operation; native teardown notifications are not a
second cancellable close request.

`app_wnd::set_icon(std::shared_ptr<const img>)` shares a top-level window
icon and `get_icon()` returns it; null selects the backend default. Like the
title, the cached icon is applied by native creation and immediately while
created. Adapters fit one square, aspect-preserving copy per native size and
keep their icon resources in the window peer or with the owning toolkit:

- Win32 sends big and small 32-bit alpha icons through `WM_SETICON`.
- SDL2 uses `SDL_SetWindowIcon`. SDL2 ignores a null icon, so clearing takes
  effect at the next creation.
- X11-family adapters publish EWMH `_NET_WM_ICON` at 16 to 128 pixels and the
  toolkit's ICCCM path: Xt `iconPixmap`/`iconMask` for Athena and Motif, an
  XView `FRAME_ICON` window for OPEN LOOK, and the WINGs miniwindow pixmap
  for Window Maker. TrueColor screens receive colour pixmaps; other screens
  receive dithered bitmaps. Masks keep alpha of 128 or more.
- AppKit has no per-window icon, so the main window sets the Dock image.
- GTK 4.14 Wayland/elementary (desktop-entry icons), Haiku (executable
  attributes) and GEM AES have no per-window icon and only cache the image.
  The GEMix desktop draws a program icon, `icons/<executable stem>.rsc`.
  When the main window's icon is applied, GEMix writes that file in the
  first resource root, `$GEM_RESOURCE_DIR` or `$XDG_DATA_HOME/gem`. It
  never replaces an existing file and ignores every failure. The build step
  `native_add_program_icon()` produces the same file with the SDK's
  `resgen` and installs it under `<datadir>/gem/icons`.
- System file and directory panels ignore the icon.

`app_wnd::set_icon_text(const std::string &)` caches the UTF-8 label a window
manager shows with the minimized window's icon, and `get_icon_text()` returns
it. Empty text, the default, follows the title: `set_title()` then also
reapplies the icon text. Creation applies the effective text and the virtual
`apply_icon_text()` updates a created window; `file_dialog` overrides it with
a no-op.

- X11-family adapters publish ICCCM `WM_ICON_NAME` and EWMH
  `_NET_WM_ICON_NAME` separately from the title: the Xt `iconName` resource
  for Athena and Motif, and `WMSetWindowMiniwindowTitle` for Window Maker.
  XView paints OPEN LOOK icon labels itself, so the adapter sets
  `ICON_LABEL` on the frame's icon and fits a custom image above that strip.
- AppKit sets `NSWindow.miniwindowTitle`, which labels the window in the Dock.
- Win32, SDL2, GTK 4.14 Wayland/elementary, Haiku and GEM have no separate
  icon label and only cache the text.

`mouse_cursor` exposes the portable system shapes `arrow`, `ibeam`,
`crosshair`, `resize_horizontal`, `resize_vertical`,
`resize_northwest_southeast`, `resize_northeast_southwest`, and `hidden`. Every `wnd`
caches its choice; `set_cursor()` is valid before or after creation, and
`get_cursor()` returns that cached value. Windows default to `arrow`, while
text editors select `ibeam` during construction. Backends apply the cache
through the protected `apply_cursor()` hook after creation, again after showing
a resource that may only then be realized, and immediately after a live value
changes. Emulated child-window backends must choose the cursor of the deepest
visible child under the pointer. A backend without a corresponding directional
system cursor must use its precision-pointer fallback rather than an unrelated
arrow.

One window may need more than one shape, because a control that owns chrome
paints regions the application never draws in. `get_cursor_at()` is the virtual
that answers for a window-local point; it returns `get_cursor()` inside the enabled client and arrow over
chrome/outside points unless a control overrides it, and it is what a backend resolving the
pointer shape by position must call. Backends that carry the shape as an
attribute of a native child window keep applying the cached choice to the whole
control.

Parents and children do not own each other; their lifetimes must be managed by
the application. A window owns its installed layout manager. Geometry changes
must update cached bounds and relayout children.

`constrain_bounds()` is a protected, pure-C++ geometry hook. The base preserves
its argument. Creation resolves it before creating the native resource, and
bounds/dimension setters cache the resolved geometry before native application.
Dimension-only setters preserve position. Single-line editors, both combo
styles and date/time pickers resolve nonzero heights to the active theme's
standard input height once a created ancestor can supply metrics. Bounds
allocations taller than that height center the control vertically; zero-height
allocations remain zero. Multiline editors retain their requested dimensions.
The cached bounds describe the resolved control, not the larger layout cell.
Date and time pickers are single composite tab stops. Their private peer
redirects focus to the native editor or composed field, without exposing
backend widget types or requiring application-managed child tab orders.

GEM supplies a 24-pixel `form_control_height` for standalone single-line
fields, combos and date/time pickers. Default-height (28-pixel) buttons resolve to the same
24-pixel height; explicit non-default button heights remain unchanged.
Property grids, toolbar hosts and settings controls retain
the compact `text_edit_height` throughout their child hierarchy. Other
backends leave the optional form metric at zero and retain their dimensions.

A child's current allocation must not become a persistent top-level minimum.
A client-filling layout must remain resizable in both directions; backend
measurement and clipping must preserve that distinction.

The layout region is derived in two documented steps. `get_chrome_bounds()` is
a protected virtual returning the host-relative area a window leaves for
non-client elements and the client after its own permanent edge furniture; the
base returns the complete bounds, so a plain window reserves nothing.
`get_client_bounds()` is that area further reduced by every visible non-client
element, and non-client strips are placed inside the same chrome rectangle.
A control that owns edge chrome, such as canvas scrollbars, overrides only the
first step, and both the client area and the strip geometry stay consistent.
Backend resize notifications must update the cache and layout without
requesting the same resize again.
Changing a non-client extent, edge, or visibility synchronizes all attached
strips, then calls the created owner’s `on_bounds_changed()` and relayouts
its children. Nested minimum-extent adjustments complete before that layout.
Top and bottom toolbars span the full chrome width; side bars occupy the
height left between horizontal strips. Rulers retain their shared corners.
Non-client painting fills the shared corners of perpendicular visible
rulers with the ruler-corner theme role before drawing the individual strips.
Portable layout may temporarily assign a child zero width or zero height. A
backend whose native window system requires non-zero dimensions must use its
minimum native backing size without changing the cached portable bounds.
The core ignores a notification repeating the cached dimensions and never lets
a layout pass re-enter itself, so a backend may report geometry freely,
including synchronously from inside the call that applied it. A backend must
report the client size its window really has once that window and its menu
exist, so the first arrangement matches the area it renders into.
Requested top-level screen coordinates are preferences. A backend must keep
the native title area within a detected work area, even when the requested
window is taller than that work area.

Top-level ownership is a second relationship and must never be represented by
`wnd::set_parent()`. An `owned_wnd` borrows an `app_wnd` owner but remains a
top-level window with screen-coordinate bounds. It is not added to the owner's
child list, is not clipped to the owner's client rectangle, and never
participates in the owner's layout. Destroying an owner's native resource must
first destroy the native resources of its owned windows. Destroying either C++
object must safely detach the non-owning relationship.

`modeless_wnd` and `modal_wnd` are the two portable owned-window bases:

- A `modeless_wnd` uses the backend's owned, transient, floating-subset, or
  equivalent top-level relationship. It remains in the normal application
  event loop, accepts controls through that loop, and does not disable its
  owner.
- On Windows and GTK Wayland (including elementary), modeless windows use
  independent native top levels so either window can move behind the other.
  The portable owner relationship still governs lifetime and modal exclusion;
  modal windows retain native ownership/transience.
- A `modal_wnd` is an owner-modal dialog. Beginning a show session centers it
  over its owner by default. Showing it starts a modal session,
  moves focus to the dialog, and prevents input to its owner and the owner's
  other owned branches. The event loop must continue to dispatch paint and
  lifecycle events; modality must not require a second portable event loop.
  Closing it supplies an accepted or cancelled `dialog_result`, ends the
  session exactly once, and restores the previous eligible owner or modal
  dialog.

Closing any owned top-level resource must release pointer capture and restore
keyboard focus to the previous eligible application window. This applies to
modeless windows and synchronous platform panels as well as `modal_wnd`; the
first control click after closure must be delivered as an action rather than
consumed only to reacquire focus.
An activation click from outside the application follows the same rule. SDL2
sets `SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH` before creating a window so the
window-manager activation click reaches the control under the pointer. If a
window manager still consumes the press but delivers its release, SDL2
reconstructs that single press/release transition once after focus gain.

Modal sessions form a stack so a modal dialog may own another modal dialog.
Only the active modal branch accepts user input. Native owner disabling,
exclusive grabs, modal-subset window feels, and toolkit modal-parent APIs are
preferred. A backend without such a facility must enforce the same rule in its
event dispatcher and keep the active modal window above blocked windows.

All owner-modal system interactions follow the same contract. File-open,
file-save, folder selection, print, page setup, color, font, message, and
similar dialogs must derive from `modal_wnd` or adapt their native panel to one
`modal_wnd` session. They must not introduce a separate ownership, focus,
result, or event-loop policy.

`file_dialog` is the shared system-panel base for `open_file_dialog` and
`save_file_dialog`. It caches an initial path, ordered `file_filter` groups,
and the selected `std::filesystem::path` values. `open_file_dialog` adds
optional multiple selection. `save_file_dialog` adds a suggested leaf name,
default extension, and overwrite-confirmation preference. These public
classes contain no native panel handles and do not pretend that a system
panel has drawable window geometry.

Filter setters accept both separate wildcard entries and semicolon lists,
trim surrounding whitespace, and return normalized patterns. Empty groups and
`*.*` mean all files, including extensionless names. Named-choice backends
apply the selected group; one-mask selectors combine all supplied groups and
must not discard later groups. Filename filters never prevent folder navigation.
If a backend appends a default save extension after its native panel returns,
it must apply the overwrite-confirmation preference to that completed
destination before acceptance.

Backends must use the operating system or toolkit file selector when one
exists. The Windows Common Item Dialog, AppKit panels, Haiku `BFilePanel`,
Motif `FileSelectionBox`, XView `File_chooser`, WINGs `WMOpenPanel` and
`WMSavePanel` are the standard paths. GEM uses the SDK extended file/save/
directory selectors and `form_alert`, including their SDK-owned placement.
Toolkits without a chooser may delegate to an installed desktop chooser. Athena
composes its own native-widget browser so modal ownership and monochrome
presentation remain in the Xt application. A backend fallback must be composed from that toolkit's
native controls rather than custom-painted substitutes. Unsupported
native options may degrade conservatively: an older single-selection chooser
may return one path, and a platform may keep mandatory overwrite confirmation.
If neither a delegated chooser nor a native-control fallback is available, the
panel must complete as cancelled and restore its owner's input state; runtime
capability absence is not an exception.

System panels may complete synchronously or asynchronously. Portable code must
observe `on_modal_close` and read paths after an accepted result instead of
depending on whether `show()` has returned. Native completion and cancellation
must end the modal session exactly once, ignore stale callbacks after explicit
destruction, and release the panel binding before application callbacks can
destroy the C++ dialog object.

Backends implement creation, display, destruction, invalidation, painting, and
event translation with identical public behavior. Add each new window type to
every supported backend and keep all platform differences below the public API.

Painted controls use the public `custom_control` base for shared focus state
and active-theme metric synchronization. Indexed painted collections use its
`collection_view` subclass. That base also owns the optional pixel-based
vertical scroll offset used by `icon_view` and `tree_view`; collections with a
different scrolling model retain their specialized policy. `accordion`,
`icon_view`, `tree_view`, and `table_view` derive from `collection_view`;
`canvas` derives from `custom_control`. These bases expose no backend handles
or toolkit types.

Interactive controls are windows, not theme drawings. `button`, `check`,
`radio`, `list`, `text_edit`, `code_edit`, `accordion`, `tab_view`, `icon_view`,
`tree_view`, and `table_view` must use the platform or toolkit's native
control when one exists. A backend without a widget set may emulate the
control through its own theme and event loop. Programmatic property setters
update cached/native state without emitting user-action signals;
backend-originated changes update the cache and emit the corresponding signal.
Sibling `radio` controls are mutually exclusive, and `list` is
single-selection with `-1` representing no selection. Keep every control in
its own same-named public, common, and backend source file. Do not collect
unrelated controls into a `controls` module or add a `_box` suffix to the
`check`, `radio`, or `list` type names.

Item collections retain their named `add_item()` or `add_column()` operation
and additionally provide `operator<<` as append-only builder sugar. The
operator must never configure a property, and it must never be the only way to
perform an append. Descriptor values such as `tab_page`,
`accordion_section`, and `tree_node()` make borrowed ownership and stable
identity explicit at the call site.

`accordion` owns section state but borrows its section content windows. Its
default single mode leaves all headers visible and assigns remaining height to
the expanded body; multiple mode keeps independent expanded states.
Its complete outer border is visible by default and can be changed with
`set_border_visible()`. A visible border insets borrowed body geometry so a
repainted child cannot cover the accordion's left, right, or bottom edge.
`tab_view` follows the same borrowing rule: it owns stable `tab_item`
descriptors but never owns the page windows. Only the selected page is
created. Programmatic selection is silent and only native user selection emits
`on_selection_change`. Backends use a standard native tab peer when one exists
and retain the same model and lifecycle through a themed host otherwise.
`icon_view` remains distinct from the text-only `list`: it owns shared image
references and item values, wraps image-and-label tiles, scrolls internally,
and exposes single selection plus activation. Windows maps it to
`WC_LISTVIEW`; macOS maps it to `NSCollectionView`, and macOS composes the
accordion from AppKit stack/disclosure controls. A backend lacking an
appropriate widget must provide keyboard-focusable input and compose its own
native theme resources rather than imitate another platform.

The OPEN LOOK backend uses XView Panel items and OpenMenu objects for its
interactive controls and menus. It must not replace an available XView widget
with a custom-painted substitute. Custom OPEN LOOK visuals use OLGX and the
active Panel color map so their font, geometry, colors, and state match those
native items. Canvas-backed collection panels are frame siblings rather than
children of the portable composite surface; their frame position must therefore
include the complete portable ancestor offset and the top-level menu height.
They must never cover a host-owned tab strip or splitter. Showing a panel or
canvas restores visible descendants above it in portable ancestor order, so
Frame sibling stacking cannot hide a nested toolbar or its hosted controls.
Invalidating a
custom collection paints into its backing Pixmap and copies the requested
region directly; it must not clear the live Panel before requesting Expose.
`icon_view`, `tree_view`, and `table_view` attach real XView `Scrollbar`
objects to that Panel (vertical where applicable and horizontal for tables).
A `canvas` creates each XView `Scrollbar` when its policy first shows that
axis and places it in the track the portable geometry reserves. One unit is
one theme line, so the arrows step a line and the last unit reaches the exact
end; programmatic scrolls move the elevator without emitting `on_scroll`.
The backend synchronizes their object, page, and view positions in both
directions and suppresses only the duplicate portable scrollbar paint; it
must not substitute an emulated track when XView supplies the native control.
Collection Scrollbars never keep keyboard focus: a Scrollbar's `KBD_USE`
returns focus to the collection's paint window and is not passed to XView,
which would otherwise draw the Frame's focus arrow over the bar's top anchor
and route keys to the bar. XView reports no resize for these Frame-sibling
Panels, so applying a collection's dimensions calls `on_native_resize()` and
emits `on_wnd_resize`, as the ConfigureNotify-driven X backends do.
Vertical XView scrollbars occupy the east-side extent reserved by the shared
renderer; a table scrollbar begins below its header, and a horizontal bar
occupies the reserved bottom extent without overlapping the corner. OPEN LOOK
alternating table rows use the active control CMS background and highlight
colors rather than hard-coded RGB values.
OPEN LOOK compact captions use rounded button geometry and the Panel
control colors, never inverse selection colors or the white 3-D OLGX edge.
The close mark is drawn directly on that caption fill and must not invoke the
ordinary button-background painter. Pin states use the OLGX menu pushpin
glyph. Disclosure and sort marks use OLGX's reported menu-mark dimensions to
center the glyph inside their semantic slot. Tree connector strokes stop
before that slot, and a collapsed branch has no downward child stem.

An OPEN LOOK owned window is an actual XView subframe of its portable owner,
not a second root frame. A window-manager dismiss destroys only that subframe
and clears its portable created state; reopening creates a fresh subframe.
Only the main application window is created as an XView root frame.

The Window Maker backend uses WINGs windows, command, switch, and radio
buttons, lists, text fields, text views, file panels, and scrollers. It must
not replace an available WINGs widget with a custom-painted substitute.
WINGs recursively destroys a window's native view tree, so the backend must
destroy and unbind portable children before destroying their native parent.
Closing any owned WINGs window restores focus and invalidates its surviving
owner; only destruction of the main application window requests loop exit.
Expose events are dispatched while WINGs file and alert panels run their
private modal loops, preventing a moved panel from leaving stale owner pixels.
When a WINGs file panel returns, the backend raises, focuses, and invalidates
the owner so its first subsequent click remains an ordinary control action.
Custom Window Maker visuals use WINGs relief drawing, screen colors, fonts,
and indicator pixmaps. The reference session normalizes the WINGs panel gray
to the desktop's `#AAAAAA` inactive-title color; only editable text/document
surfaces are white. Tables use the session's `#D7D7D7` body, `#C8C8C8`
alternate row, `#555555` selection, and `#808080` header roles. Table,
accordion, collection, and table headers share the same compact edge recipe:
white on the left only, black on top, and dark on the right and bottom.

Application menus retain check state in the portable `main_menu` model.
`menu_check_item{id, label, checked}` declares a toggling command; ordinary
items remain momentary. `set_checked(id, value)` is silent before and after
attachment, and `get_checked(id)` reads the cached state. Setters ignore
unknown IDs, separators and ordinary commands; their getter result is false.
User selection, mnemonics and accelerators toggle a checkable command exactly
once before `app_wnd::on_menu` emits its ID. Modal-blocked input must neither
toggle nor emit; native widgets that already toggled must restore the model.
Backend marks are synchronized before application notification, without
rebuilding the menu. Destruction/recreation preserves the model. Native
menu state/indicator APIs provide the mark where available; painted menus
reserve a gutter so marks do not overlap labels or shortcuts.

Window Maker application menus are click-persistent context-style popups, not
press-drag WINGs selector buttons. Portable menu text supplies a mnemonic with
`&`, a literal ampersand with `&&`, and an accelerator label after a tab. The
backend must size the popup to both columns and support mouse dismissal,
mnemonics, arrow navigation, and accelerators. After one top-level title opens
a menu, pointer motion across another top-level title switches the posted
popup without requiring another click. `menu_separator` is a
non-command structural entry: every backend maps it to its native separator
or native-themed separator row, excludes it from command dispatch, and skips
it during keyboard navigation. A popup uses a black outer box
plus a raised inner relief with white top/left and dark bottom/right edges;
menu-item painting and hit testing stay inside both frame layers. The flat
application menu strip ends with the native one-pixel dark separator before
client content; title
repaints and window resizing must preserve that rule. `icon_view`, `tree_view`,
and `table_view` attach actual WINGs scrollers and suppress only the duplicate
portable scrollbar painting. Their native child extents occupy the reserved
strips without covering table header cells or content; a table's vertical
scroller spans the complete right strip beside both header and body, while a
horizontal scroller ends before it. A Window Maker table stretches its last
visible column across otherwise-unused viewport width without changing the
column's semantic width or creating horizontal overflow.
The basic text-only `list` remains a genuine `WMList`, including its WINGs
input and scroller. Because the stock painter uses white for selection, the
backend must use `WMSetListUserDrawProc` to apply the same dark-gray selection
and light-gray selected text roles as Window Maker collections and tables;
unselected rows retain the panel gray. The Window Maker implementation of
`theme::draw_list_item` uses those identical roles so native and themed list
presentation cannot disagree.
WINGs sort-arrow pixmaps contain a resource-paper color even when their
supplied mask covers it. The backend color-keys that paper and composites only
native glyph pixels onto the semantic header surface. One-color disclosure
pixmaps cannot be safely separated from that paper on common WINGs builds, so
the backend paints the native compact filled right/down triangle directly
through `theme::draw_disclosure`; an arrow must never introduce an opaque
square background or disappear with its mask.

### Selectable outer edges

Every `wnd` and `non_client` carries a `border_sides` mask (`top`, `right`,
`bottom`, `left`, `none`, `all`). The default is `all`, preserving existing
appearance. `set_border_sides()` changes the control's outer frame; it does
not introduce a frame on an unbordered panel/canvas, remove check/radio
indicators or internal separators, or change an OS top-level window frame.
Shared drawing stages use `gpx::draw_border()`. Native adapters mask their
existing edges; widget metrics remain native-owned. Tree and accordion
`set_border_visible()` remain all/none convenience setters. Accordion body
insets follow the selected left, right, and bottom edges.

Mac rounded-button edge masks use the intrinsic native control height and
AppKit alignment rectangle rather than trimming the outer view margin.
The same clip applies to native painting and layer composition, so disabling
an edge removes the inset bezel while retaining AppKit's rounded drawing.

### Input and asynchronous receiver lifetimes

Every created window has a portable lifetime token alongside its opaque
peer. Destroying the native resource invalidates that generation before
application reset callbacks; recreation makes a new generation. UI delivery
endpoints hold weak tokens and never inspect a window on a posting thread.
Keyboard held/focus state remains peer-owned, rather than in a global map.
Service teardown must not wait for a callback on a UI loop which is ending.

Window destruction ignores reentrant `destroy()` calls while teardown is
in progress, including calls from input-cancellation handlers. Failed native
creation invalidates its window generation before releasing the peer.

### Pointer boundaries, motion and capture

Append `mouse_cursor::hidden` without renumbering existing shapes. Hiding is a
window client policy; backend resolution rejects outside, chrome, disabled,
non-visible and inactive regions. The deepest eligible region wins; children
do not inherit their parent's hidden choice. Restore native visibility on
root leave, focus loss, menu/modal takeover and teardown. A policy/geometry
change refreshes the native cursor without requiring another motion event.

`on_mouse_enter`/`on_mouse_leave` report the window's own input client, separate
from capture delivery. Cache inside state before notifications and emit leave
before entering the next target, at most once per transition. Positions are
informational; native exits may use the last point. Validate weak resource
generations between callbacks because either target can be destroyed.

`on_mouse_motion` reports float deltas and explicit absolute/relative kind and
logical-pixel/device-count units. Absolute compatibility `on_mouse_move` remains
available; relative events never invent an absolute position or emit that signal.
Absolute deltas derive from the existing logical coordinate stream, with a zero
baseline on entry/cancellation/capture-mode change. This does not add fractional
DPI coordinates to the existing 16-bit absolute API. Applications subscribe to
one motion signal, not both. Current adapters do not claim unaccelerated input.

`mouse_capture` is a move-only UI-thread lease backed by a weak generation.
`get_active()` becomes false on real loss or owner teardown; release is
idempotent and a stale destructor cannot release another lease. Acquisition
requires a created, visible, focused, enabled client and rejects competing
leases or unsupported modes atomically. Drag routes outside movement/buttons;
relative mode additionally hides/confines according to the backend. Require a
visible release action and shortcut in applications. Capability availability
does not guarantee acquisition success. Unavailable/raw modes fail explicitly.

Focus/capture loss and menu/modal takeover clear button/capture bookkeeping and
restore backend state before notifying a live receiver through the virtual
mouse-cancel hook. Destruction performs silent cleanup, never callbacks into a
dying object or fabricated releases. Ordinary hover exits cancel held input;
existing captured canvas gestures continue outside and receive cancellation
on actual loss. Canvas cancellation resets its scrollbar pressed/hot state.

## 6. Painting in Windows

`gpx` is the portable, abstract drawing interface. It provides common drawing
state and operations for clipping, clearing, lines, rectangles, ellipses,
polylines, polygons, bounded text, and cropped or scaled images. Its API must
use only public Native types and should return `gpx &`
from drawing and state-changing operations when chaining is useful.

Use concrete contexts for different drawing targets:

- `gpx_wnd` draws into a created window and borrows that window.
- `gpx_img` draws into an owned background image and borrows that image.
- Per-window renderers, buffers, and cached drawing objects remain in the
  internal peer. Other target handles and caches remain in private bindings.

Both context types implement the complete `gpx` contract on every backend.
Their initial clip is the complete target bounds; paint dispatch replaces a
window context's clip with the invalid region. Selecting an explicit font must
affect drawing and measurement in the same way for both targets.
`draw_text()` interprets its position as the top-left of the text line; native
APIs that accept a baseline must add the selected font's ascent internally.
`save_state()` returns a move-only guard that restores ink, paper, pen, font,
and clip. Nearest image scaling must retain exact samples; linear scaling must
preserve source alpha. Bounded text must clip and support logical horizontal
alignment, vertical alignment, and end ellipsis without exposing backend text
layout types.

`img` owns pixels in top-to-bottom RGBA order and provides PNG and JPEG file
and memory I/O. Decoding detects the format from the encoded signature rather
than a filename. Encoding selects the format explicitly for memory output and
from `.png`, `.jpg`, or `.jpeg` for file output. PNG preserves RGBA data; JPEG
discards alpha and decodes as opaque. Backends use operating-system codecs
where those are part of the platform and use shared image libraries where the
window system has no codec service. Codec handles and foreign-library types
must remain below the public API. File load and save accept
`std::filesystem::path`.

Image transformations are explicit values from `native/image_filters.h`.
`image >> resize(width, height) >> dither()` executes left to right and returns
an independent `img` at each step. Sources remain unchanged. Resize defaults
to nearest sampling; optional linear sampling clamps edges and interpolates
premultiplied colour before returning straight-alpha RGBA. Dither uses a
fixed 4x4 Bayer matrix and luminance to produce black/white RGB, preserving
alpha and dimensions. Drawing never reapplies filters implicitly.

GEM window work areas compose into peer-owned RGBA storage and present through
32-bit BGRA overlays. Images, later primitives, text and child chrome retain
drawing order and clipping. AES still owns window frames and menus. Both direct
Rasta and gemd adapters follow visibility, movement, resize and destruction;
no GEM type or presentation switch enters the public API. The SDK limits
simultaneous overlays and their dimensions; allocation/upload failure is
reported explicitly instead of silently reducing colours.

A native expose or paint event must be translated into one synchronous
`on_wnd_paint` emission on the UI thread. The `wnd_paint_event` contains the
invalid rectangle and a borrowed `gpx &` whose concrete context is `gpx_wnd`.
The context is valid only during the callback; handlers must not store or
delete it. Painting must honor the invalid rectangle and active clip.

`invalidate()` only schedules a repaint. It must not emit the paint signal
directly. Each backend is responsible for preparing its context, presenting
buffered output when required, and releasing all graphics resources during
window destruction. SDL2 requests accelerated rendering without blocking
vertical synchronization: presentation shares the input/UI-delivery thread.
Invalidation coalesces complete frames; animation producers own their pacing.

## 7. Custom Drawing

Use the public abstract `theme` interface when custom controls or visuals must
match the active platform. `theme::create()` asks the active backend for a
short-lived implementation around a borrowed `gpx &`. The interface exposes
the same semantic primitives and states on every backend, including common
button, check, radio, list, editable-text frame, menu, semantic surface,
selection, focus, disclosure, separator, scrollbar, text, hot, pressed,
selected, disabled, focused, and active states. Appearance logic must live
in the platform or toolkit implementation, not in the backend-neutral library
root.

Theme rendering follows these rules:

- Prefer native theme or toolkit functions when they can draw into the target.
  Examples include Windows theme drawing, Motif `XmeDraw*` primitives,
  XView's OLGX primitives, and WINGs `W_DrawRelief` and indicator resources,
  as well as equivalent AppKit or BeAPI facilities.
- Fall back to portable `gpx` operations when no suitable native primitive
  exists. When a toolkit can snapshot its controls, compose those native
  pixels into image graphics too; an image destination alone does not require
  a different control appearance.
- Reusing colors alone is not equivalent to using the native renderer. A
  derived control's stock theme stages must use the matching native control
  or native CSS-part painter when one is available.
- Obtain colors, fonts, spacing, and dimensions from the backend wherever
  possible; do not hard-code one platform's appearance into shared code.
- Preserve the caller's `gpx` state after drawing a theme primitive.
- Keep platform types and native calls inside the backend implementation.

Adding a theme primitive requires updating the shared interface and every
backend. A backend may report that native drawing is unavailable, but it must
provide a usable portable fallback with the same states and public behavior.
Adding a new public `wnd` subclass still requires lifecycle, event, and drawing
support in every backend as described in Section 5.

Public controls must remain inheritable. Their semantic painting is divided
into protected virtual template-method stages. Simple controls dispatch
background, border or indicator, text/content, and focus stages from their
complete `draw_control()` entry point. Collections expose the corresponding
row/cell, image, disclosure, and scrollbar stages. `app_wnd` and `panel`
expose their background stage, and `split_view` exposes separate splitter
background and grip stages. The base implementation performs the actual
default drawing inside each virtual method. A renderer calls each virtual
stage in place; it must never paint a default part first and invoke an owner
callback afterward. This lets an override replace a part completely or call
the base implementation and add decoration without double painting.

Native-widget backends retain the toolkit's interaction, accessibility, and
metrics and use its supported owner-draw, custom-draw, cell/view, expose, or
repaint mechanism to enter the same virtual stages. The stage's base
implementation uses that backend's semantic `theme` primitives. Shared
renderers and backend adapters use an internal friend dispatcher when they
need access to protected stages; public headers never expose native handles.
Every new control event and every new painted part requires corresponding
virtual behavior and painting coverage in all backends plus a derived-control
test that overrides and calls base.

On Windows and macOS, exact stock control types retain the operating system's default
painting. Derived controls select the owner/custom-draw extension path, as
with derived status bars. Do not owner-draw an ordinary Windows button,
check, radio, tree, icon view or table header just to invoke portable base
stages. Unsupported virtual group rows are a documented exception.
AppKit tables and outlines use native text/image cell subviews and native
headers; collection items compose native image/text views and selection
decoration. Stock accordions compose native disclosure controls in a scrolling
stack, without a second portable paint pass. Derived classes retain staged
drawing for intentional application customization.

The default application and container surface is the backend's `panel` role;
editable text and item-bearing views use the contrasting `content` role.
Complete theme primitives for checks, radios, and similar controls must use
the same metrics and semantic roles as the corresponding live control's base
draw stages, so an application-painted sample is not a second visual design.

`theme::draw_toolbar_button()` paints a menu-styled command without a submenu
mark. Its default delegates to menu-title drawing; native adapters omit marks
where menu titles themselves carry them. AppKit overrides it with
flexible-height native button drawing to match its live edge-toolbar buttons. Windows
uses native Toolbar theme parts and Haiku uses flat BControlLook buttons;
stock bars use their respective native toolbar controls.
`theme::get_toolbar_text_color(state)` supplies the foreground for separately
painted tool labels and monochrome images. Its default follows menu states;
GTK overrides it with native button foregrounds for normal, hot, pressed,
selected and disabled tools, matching its button-based background.

`theme::draw_toolbar_icon(image, bounds, state)` owns toolbar artwork state
painting. The default tints black/transparent masks with toolbar foreground
and preserves color artwork. GEM uses binary black/transparent stippling for
disabled masks, matching its classic disabled stock text. Enabled and selected masks retain normal theme ink.

## 8. Application

`app::set_name()` and `app::get_name()` own application identity. If unset, the
first name read captures `app::argv[0]`'s filename, preserving case and extension.
The name must be a nonempty UTF-8 filename component, at most 255 bytes, with no
control characters, path separators, or `.`/`..`. Explicit names obey the same
contract. Naming is thread-safe after launcher initialization and does not
change window titles. Missing startup arguments without an explicit name throw
`std::logic_error`; settings should be constructed after entering `program()`.
The name supplies the namespace for new `configuration<T>` bindings (Section 17).

Input capabilities are queried through the portable `app` interface.
`get_physical_keyboard_supported()` describes press/release packets;
`get_unicode_text_input_supported()` independently describes native keyboard
text beyond ASCII. A false Unicode capability does not change signal encoding:
`canvas::on_text_input` still carries UTF-8, limited to the transport's subset.
Applications must query capabilities rather than inspect toolkit/platform names.
Native editors hosted inside a canvas retain keyboard priority over the host's
text composition; unused canvas handlers must not swallow an editor's input.

Application code must define `program()` instead of an operating-system entry
point. Not every target starts through a conventional `main()`; a backend may
require `WinMain`, `main`, or another native launcher. The backend owns that
launcher, normalizes its arguments, initializes `app::argc`, `app::argv`, and
`app::envp`, then calls `program()` exactly once.

~~~cpp
int program(int argc, char **argv) {
    main_window window;
    return native::app::run(window);
}
~~~

`program()` is the portable application entry point. It must use only the
public Native API, construct the main `app_wnd`, and return a process exit code.
It must not define or call a platform entry point, start a backend event loop
directly, or depend on native argument types.

`app::post()` work must execute after native dispatch, including when no new
input arrives. Blocking loops install a thread-safe wake target and remove it
before teardown. Windows uses a thread message; Haiku uses a messenger to the
application looper. X11/Athena uses a nonblocking pipe registered as Xt input
and drains work after `XtAppProcessEvent()` returns. Posting threads never call
Xt or Xlib, and teardown excludes writes to closed descriptors. Deferred popup
commits rely on this production path.

The startup classes have distinct roles:

- `app` is a static coordinator and must not be instantiated or derived from.
- `app_wnd` is the portable top-level application-window base. The unowned
  instance passed to `app::run()` is the main window; `modeless_wnd` and
  `modal_wnd` derive from it through `owned_wnd`.
- The application owns its main-window object. It must remain alive for the
  complete call to `app::run()`.

Constructors configure portable state and connect signals but do not create
native resources. Create child controls from `on_wnd_create`, after the main
window and its bindings exist.

`app::run()` owns the standard startup sequence:

1. Reject a second active application loop and register the borrowed main
   window.
2. Initialize shared application state and detect screens.
3. Create and show the main window.
4. Enter the backend implementation of `app::main_loop()`.
5. On exit, destroy remaining native resources, clear the main-window pointer,
   and return the backend exit code.

Application code should call `app::run()`, not `app::main_loop()`. Backends
implement only the native launcher and event loop; they must preserve this
public startup order and return the value produced by `program()` to the
operating system. `app::main_wnd()` returns a borrowed pointer only while
`app::run()` is active and must return null before and after that interval.

A toolkit action callback may run while the toolkit dispatcher still borrows
the emitting widget. Such a backend must queue portable signals and lifecycle
actions until the native dispatcher returns. In particular, WINGs callbacks
must not let application code destroy the active view inside `WMHandleEvent`.
WINGs schedules this portable work through its idle dispatcher as well as the
outer loop, because file panels, alerts, and other WINGs code may temporarily
run a private event loop. One idle turn processes one captured batch; work
caused by that batch is deferred to a later turn so native/portable geometry
feedback cannot spin inside one dispatch. The backend releases or invalidates
any callback binding before a deferred signal can destroy its portable or
native object.

## 9. Screens

`screen::detect()` runs before the main window is created and replaces the
process-owned screen snapshot. Each backend reports active displays using the
same virtual coordinates as windows.

Each screen stores a contiguous index, full bounds, work area, and primary
flag. Work area excludes system UI when available and otherwise equals bounds.
Exactly one detected screen must be primary.

`count()`, `at()`, `primary()`, and `virtual_bounds()` use the cached snapshot
without native queries. Returned pointers remain valid until the next
`detect()`. No displays produce an empty snapshot; detection failures throw
`std::runtime_error`.

## 10. Fonts

Internal implementation: [font patterns](../manuals/book-of-native/PATTERNS-FONTS.md).

Fonts belong to one of two categories: stock fonts supplied by the active
platform or toolkit, and portable TrueType fonts supplied by the application.
The distinction is part of the public contract. A backend must not silently
replace a portable font with a stock font or treat an arbitrary platform font
as portable.

Stock fonts provide the native look and feel. At minimum, every backend must
provide semantic roles for:

- the general system font;
- the system fixed-pitch font;
- the system icon-label font;
- title text;
- small secondary text; and
- controls and menus.

These roles are requests for meaning, not for a particular family name. A
backend obtains the closest corresponding font from the operating system,
desktop, or toolkit and may map several roles to the same native font when no
distinct role exists. Stock fonts are therefore expected to differ between
backends and machines. They are process-owned, returned as borrowed
references, and must remain valid for the lifetime of the initialized backend.
Application code must not destroy or modify them.

All non-stock fonts are portable TrueType fonts. The application identifies
the exact font resource and face rather than only naming a locally installed
family. Every backend must render from those same font bytes. It may use a
native TrueType implementation when that implementation preserves the
portable behavior; otherwise it must use a shared font library. It must not
search host-installed fonts, substitute another family, or fall back to a
stock font when the requested resource cannot be loaded.

The public font API must provide functions that enumerate fonts installed on
the current system. Enumeration returns portable descriptions such as family,
style, weight, and available face names; it must not expose platform handles
or toolkit types. The result is inherently machine-specific and is intended
for font pickers and other discovery interfaces. Selecting an enumerated font
does not make it portable: applications that require identical rendering must
still supply the exact TrueType resource.

Portable fonts must be creatable from either a file or an in-memory byte
buffer. Both creation paths have the same face-selection, sizing, validation,
and rendering behavior. File creation reads the resource during creation and
must not depend on the file remaining open afterward. Memory creation copies
or otherwise owns the bytes needed for the complete lifetime of the font; it
must never retain a borrowed pointer to application memory. Collections must
allow an explicit face index in both creation paths. Enumerated and selected
file resources are `std::filesystem::path` values.

For a portable font, the following behavior must be backend-independent:

- UTF-8 decoding and missing-glyph handling;
- face selection, size, weight, and style;
- glyph advances, kerning, line metrics, and text bounds; and
- the placement and alpha coverage produced by `gpx::draw_text()` for the same
  text, font data, graphics state, and scale.

Every font exposes editor-oriented measurements without requiring a drawing
operation. `font_metrics` reports positive ascent, descent, leading, total
line height, and maximum character advance in pixels. `text_metrics` reports
the visible width, line height, and cursor advance of a UTF-8 string.
`measure_character()` accepts one Unicode scalar value; surrogate values and
values above `U+10FFFF` are invalid. An empty string has zero width and advance
but retains the selected font's line height.

The same measurements are available through `gpx`, where they always use the
currently selected font. This is the canonical path for editor layout: line
spacing comes from `get_font_metrics()`, cursor movement comes from
`measure_character().advance`, and selection or run bounds come from
`measure_text()`. A backend must use the same native face and shaping or
rasterization path for measurement that it uses for `draw_text()`.

Malformed data, an unsupported TrueType face, an invalid face index, or an
invalid size produces an invalid `font_t`; drawing with an invalid explicitly
selected font is a no-op. Failure must be observable through `valid()` and
must not change the selected font or leak a partially created native resource.

`font_t` owns non-stock font registrations and remains move-only. Its public
description contains only portable values; parsed font data, rasterizer state,
and native handles remain in private shared or backend bindings. Moving a font
preserves its opaque identifier and rendering behavior. Destroying it releases
all associated registrations and cached glyph resources. A `gpx` borrows its
selected font, so that font must outlive every drawing operation that uses it.

## 11. Clipboard

`clipboard` is the portable, process-facing stream for exchanging data with
the system clipboard. It must be declared in `include/native/clipboard.h`,
implemented at the common and backend levels, and included by `<native.h>`.
Its public interface contains only Native and standard C++ types. Native
clipboard handles, atoms, pasteboards, messages, locks, and retained provider
objects belong in private backend bindings.

A clipboard stream is opened for either reading or writing and is move-only.
A read stream represents one consistent snapshot of the advertised system
formats. A write stream stages one or more representations and publishes them
only when explicitly committed. Destroying an uncommitted write stream must
leave the previous system clipboard unchanged. This transaction boundary is
required because many systems replace every existing representation when new
clipboard content is published.

The stream is typed rather than an unstructured sequence of native bytes. It
must enumerate available `clipboard_format` values, report whether a format is
present, and provide typed read and write operations. The minimum portable
formats are:

- `text`, represented publicly as valid UTF-8. Backends convert native Unicode
  encodings and platform line endings at the boundary. Portable text uses
  `\n`; an embedded null is not portable clipboard text and must be rejected.
- `image`, represented publicly as an owned `img` in top-to-bottom RGBA order.
  Alpha must be preserved whenever the native clipboard supports it. A backend
  may publish PNG and a native bitmap representation together to maximize
  interoperability, but both describe the same image.

Reading an unavailable format is a normal condition and must be distinguishable
from a backend failure. Malformed external data, invalid UTF-8, impossible
dimensions, integer overflow, and unreasonable allocation sizes must be
rejected before constructing a public value. A failed read or commit must not
leak a native resource or leave a clipboard lock held. Convenience operations
may transfer a complete string or image, while the underlying stream must also
permit bounded byte transfer so large or future formats do not require an
additional unbounded copy.

One clipboard item may advertise several formats. Format preference is
deterministic: text readers prefer the system's Unicode representation, and
image readers prefer a lossless representation with alpha before falling back
to another native bitmap representation. Backends must not return an arbitrary
format based on enumeration order. Unknown native formats may be ignored; a
future portable custom-data API must identify them with stable MIME-like names
rather than platform numeric identifiers.

Clipboard access belongs on the UI thread unless a backend explicitly
documents a safe marshaling path. A native lock or borrowed data pointer must
never remain live while an application signal or callback runs. Read data is
copied into portable ownership before returning to application code. For a
system with delayed rendering or selection ownership, the backend retains a
portable copy of committed representations until ownership is lost or the
application shuts down.

Backends use the standard system mechanism:

- Windows uses the system clipboard and publishes interoperable Unicode text
  and bitmap/image formats.
- macOS uses the general AppKit pasteboard.
- Haiku uses `BClipboard` and Translation Kit-compatible image data.
- X11 toolkits implement the `CLIPBOARD` selection, advertise `TARGETS`, and
  serve Unicode text and image targets. The `PRIMARY` selection is separate
  and must not silently replace the portable clipboard. XView backends use
  its Selection package, and WINGs backends use WINGs selection handlers,
  while preserving those X11 targets and ownership rules.
- SDL2 may use SDL's clipboard support where it is complete and must use the
  active platform service or a suitable foreign library for unsupported image
  transfer.
- GEM uses the AES scrap mechanism, publishes conventional `SCRAP.TXT` and
  monochrome `SCRAP.IMG`, and may additionally publish `SCRAP.PNG` to retain
  the portable RGBA representation. Reads prefer the lossless PNG form and
  fall back to the standard IMG form.

X11 selection conversion and other asynchronous native APIs must integrate
with the existing backend event dispatcher. They must not start a second
portable event loop. If acquisition cannot complete immediately, the backend
may complete the read through a clipboard signal or callback, but synchronous
and asynchronous backends must expose the same snapshot, format preference,
ownership, and error rules.

Every control for which clipboard operations are meaningful must use this
shared service rather than calling a backend clipboard API directly. Text-edit
controls must implement copy, cut, and paste for the current selection, use the
platform's conventional keyboard shortcuts, and preserve Unicode text. Copy is
allowed for a read-only control; cut and paste are not. Cut removes the selected
content only after the clipboard commit succeeds, and paste changes the control
only after input has been validated. Image editors and image-selection controls
must similarly copy and paste the portable `img` representation. Programmatic
clipboard operations must follow the same change-signal rules as the
corresponding programmatic control edits.

Tests must cover Unicode text, line-ending conversion, empty and unavailable
formats, RGBA image round trips, alpha preservation, multi-format commits,
failed commits preserving old content, ownership loss, and control-level
copy/cut/paste behavior. Each hosted backend also needs an integration test
that writes through one clipboard object and reads the resulting system data
through another.

## 12. Text editing

Text editors inherit the explicit `wnd::tab_order` navigation contract in
Section 5. `text_edit::enter_as_tab` defaults to true for single-line editors;
its setter is cached and applies immediately. Enter and keypad Enter then
traverse, with Shift reversing direction. Multiline editors retain newlines.

`text_edit` is the portable editable-text window and is declared in
`include/native/text_edit.h`. It is a `wnd`, participates in the normal child
window lifecycle and layout, and uses a native text control whenever the
active system or toolkit supplies one. Its public state contains only UTF-8
text, an immutable editing mode, read-only state, and a portable validator.
Native text buffers, delegates, callback records, selection positions, and
emulated cursor state remain in the internal peer; callback handles remain in
backend bindings.

The construction-time `text_edit_mode` is either `single_line` or
`multi_line`. Single-line values contain no line breaks. Multiline values use
only `\n`; carriage returns are native boundary details and never enter the
portable cache. Both modes require canonical scalar-value UTF-8 without an
embedded null. Text returned by `get_text()` is the last accepted complete
value, not a borrowed native buffer.

An optional `text_validator` receives the complete proposed UTF-8 value for
every user-originated insertion, deletion, replacement, and paste. It returns
true to accept that value and false to reject it. A backend with a pre-change
hook rejects the native edit before it is applied. A backend with only a
post-change notification restores the last accepted cache before application
signals run. The validator is synchronous on the UI thread, should be fast and
side-effect-free, and must never receive malformed or mode-incompatible text.
Installing a validator that rejects the current value is an error.

`set_text()` validates and applies a programmatic value without emitting
`on_change`. A validated user or native edit updates the portable cache first
and then emits `on_change` once with the complete new value. Rejected edits do
not change the cache and do not emit. Read-only state disables insertion,
deletion, cut, and paste, while selection and copy remain available.

Selection and clipboard behavior is consistent across backends. `copy()`,
`cut()`, `paste()`, and `select_all()` expose direct operations. The native or
emulated key dispatcher routes the platform's conventional Ctrl/Command
shortcuts through those same operations, so keyboard paste cannot bypass
validation. A clipboard failure is not reported as a text change. Cursor and
selection offsets may use a backend's native units privately, but conversion
to the portable cache must preserve complete Unicode scalar boundaries.
Emulated editors paint selected text with the same active and inactive
selection background and foreground roles used by collection controls; they
must not introduce a backend-local highlight color.

Backend controls are selected as follows:

- Windows uses the standard `EDIT` control.
- macOS uses `NSTextField` and scrollable `NSTextView` controls.
- Haiku uses `BTextView`, with a `BScrollView` for multiline editing.
- X11/Athena uses `AsciiText`, and OpenMotif uses `XmTextField`/`XmText`.
- OPEN LOOK/XView uses native `PANEL_TEXT` and `PANEL_MULTILINE_TEXT` items.
- Window Maker/WINGs uses native `WMTextField` and `WMText` widgets.
- SDL2 and GEMix keep cursor, selection, focus, and scrolling in private
  bindings and draw through their backend-owned native-look facilities. SDL2
  reclamps retained horizontal scrolling whenever editor bounds change, so a
  temporarily zero-width editor cannot reopen with its value off-screen.

WINGs exposes selection mutation but does not publicly expose a
`WMTextField` selection query. The Window Maker peer therefore remembers a
programmatic whole-value selection until the next user key/button edit or
text replacement. Direct Copy/Cut/Paste operations must observe that logical
selection exactly as the visible native field does.

Tests must cover both modes, Unicode cursor boundaries, selection replacement,
read-only behavior, programmatic and native change-signal rules, live
validation of typing and paste, direct clipboard functions, standard keyboard
shortcuts, and rejected-edit cache preservation.

## 13. Advanced tables

`table_view` is the model-backed, multi-column collection control. It remains
separate from the owned, single-column, text-only `list`. Its public interface
uses stable non-zero row IDs, group IDs, semantic column IDs, UTF-8 strings,
portable images, and Native geometry only. Platform indexes and widget objects
never become public identity.

A `table_view` borrows a `table_model`; the model must outlive the view or be
detached first. The model supplies its logical row count, stable row IDs, and
cells lazily. `table_store` is the materialized convenience implementation,
not the storage architecture of the control. Backends must not build one
native object per row for a virtual model. Visible-row mapping is compact in
the number of groups, so a million-row model does not require a million-row
mapping array.

Scrollbar visibility uses `scrollbar_policy`, declared in
`include/native/scrollbar.h` and shared with `canvas`. It is one definition
with one qualified name; `table_view.h` must not redeclare it.

The final visible column fills unused viewport width by default on every
backend. `set_fill_last_column(false)` opts out. Fitting changes presentation,
not the configured semantic column width, and horizontal overflow retains the
configured widths.

Columns have stable IDs and cache title, width constraints, visibility,
alignment, image, resize, reorder, and sort capabilities. Group ranges are
ordered, disjoint logical row ranges. Expansion is view state: collapsing a
group hides display rows without removing logical rows, stable selection, or
search results. `find_and_reveal()` may expand a group to reveal the match.

All table adapters support dragging visible header dividers in both data
modes. The table-wide resize flag and each column's `resizable` flag must
both permit the gesture. Widths remain within the column's minimum and
maximum; a resize release must not also sort or activate a row. Painted
adapters share divider geometry with their renderer, including horizontal
scrolling and trailing-column fitting, and keep drag state in the window
peer. Native adapters retain their toolkit's header interaction. Each changed
width emits one resize notification; a continuous drag may emit several, but
unchanged widths emit none. Cancellation and destruction release gesture
state without inventing a click.

Programmatic model, selection, sort-indicator, column, group, and scroll
changes update native state without emitting user-action signals. Native
selection, activation, sort, resize, reorder, and disclosure actions update
the portable cache first and emit exactly one corresponding signal. Model
incremental notifications preserve selection and scroll anchors by stable ID
when those rows still exist. A complete reset rebuilds the visible mapping,
removes stale selection, and clamps scrolling without consulting obsolete row
indices.

Row height is a complete row/selection height, not merely text padding.
`set_row_height()` installs an explicit portable height and `std::nullopt`
restores the backend's `theme::metrics::table_row_height`. Backends choose a
native default independently from compact list-item height. The Window Maker
default includes the vertical spacing used by the reference Task Manager, so
its selection fill occupies the same taller row rather than hugging the text.
Table painting has a separate protected `draw_border()` stage invoked after
headers, rows, and portable scrollbar parts. Its base implementation draws the
backend-requested `table_outer_border_extent`; it must not be folded into the
initial background stage because edge-aligned content can overpaint it. A
library-painted table passes the complete control bounds so its right and
bottom edges include the scrollbar reservations. When the default trailing
column fitting is active, its header also covers the top-right area above a
vertical scrollbar. Native scroller hosts may retain separately framed native
controls. Window Maker uses a one-pixel black top/left and white bottom/right
relief. Column-header cells use their distinct table-header surface role.
GEM table-header surfaces have no individual outlines. Their vertical
separators, outer table frame and continuous header-bottom rule supply the
edges, including for ungrouped virtual tables. Table groups use
`theme::draw_table_group_background`, which defaults to the ordinary header
surface. GEM omits the group band's top edge while retaining its side and
bottom edges, preventing doubled rules at header and group joins.
Window Maker table and collection headers have a white left edge only; their top
edge remains black, matching the reference Task Manager rather than an
ordinary raised-button relief.

Library-painted tables normally distribute the final visible page over the
complete body when its height is not an exact multiple of row height.
`theme::metrics::table_fit_visible_rows` defaults to true; Haiku disables it
to preserve the same row pitch as its native materialized table, clipping the
last row at the viewport edge instead of compressing every row. Both Haiku
table modes use real `BScrollBar` controls, and honor alternating-row state.
Native-pitch scrolling counts full rows at its endpoint so the final model
row can be revealed completely. Painting, paging, and native scrollbar hosts
share the same viewport geometry, including scrollbar reservations.
With page fitting enabled every visible row is complete. Their
complete outer frame is the last paint stage. A portable scrollbar includes
decrement and increment arrow buttons, a page trough, and a gripped thumb; all
parts use the active backend palette.

Pointer hit testing on a library-painted table uses the theme metrics cached
when the control was created. An emulated child may paint into its root
window and have no child `gpx`; input routing must not call `get_gpx()` on
that child merely to recover row or header geometry.

Windows uses report-mode `WC_LISTVIEW`, `LVS_OWNERDATA` for virtual data, and
native ListView groups for explicitly materialized data. macOS uses
`NSTableView`. OpenMotif uses one Motif-themed viewport with native
`XmScrollBar` peers for both materialized and virtual data. `XmContainer`
does not provide the virtual-row and grid-line contract. Haiku
uses its Open Tracker-licensed `BColumnListView` library for materialized data
and a `BControlLook` viewport host for virtual data. Athena, XView, WINGs,
SDL2, and GEM use their own toolkit host, focus path, theme resources, and
native-looking semantic table painter where no adequate table widget exists.

Search supports exact, prefix, and substring matching, optional case folding,
selected columns, start position, and wrapping. The default implementation
scans lazily and performs deterministic Unicode scalar matching. Large or
indexed models should override `find()` while preserving the same result
contract. Tests must cover stable selection, groups, model notifications,
search modes and Unicode, signal rules, backend lifecycle, and a million-row
model that proves cells are requested only for visible rows.

Portable table pointer input preserves Ctrl toggling and Shift display-row
ranges in multiple-selection mode; native adapters retain the same modifiers.

### Table header acceptance

Header resize and reorder gestures are distinct: divider dragging resizes;
center dragging reorders when enabled; clicks request model sorting. A resize
that shrinks content clamps the horizontal viewport. Indicators must fit the
header and use native glyphs or the same filled-triangle family as disclosure.
Adapters must leave pointer shape and painting functional after gestures and
window closure. The [table UAT catalogue](../uat/TABLES.md) records acceptance
steps; build/runtime evidence and manual desktop results remain separate.


## 14. Source editing

`code_edit` is the portable source editor and extends the overlapping
`text_edit` contract. Its private document contains canonical UTF-8 with `\n`
line endings. Every public position and span is a UTF-8 byte offset on a
scalar boundary; lines are zero based. Tabs remain bytes in the document, and
`tab_width` affects presentation only. Invalid UTF-8 read from disk is
replaced with U+FFFD and exposed through a load warning.

File translation happens only in `load()` and `save()`. A load strips and
remembers a UTF-8 BOM, detects LF, CRLF, or CR endings, and normalizes the
buffer. A save restores the selected line ending and preserves a loaded BOM
when requested. Syntax styles, diagnostics, markers, selection, caret,
scrolling, and completion items never become file bytes. Optional session
JSON is application state; Native does not define or access a sidecar file.
The remembered source location and all path-taking operations use
`std::filesystem::path`.

All mutations pass through insert, erase, or replace operations. They rebuild
the line index, remap overlays, record a document-local delta undo step, and
emit text-change signals only for accepted edits. Programmatic `set_text()`
clears undo and overlays without emitting. Marker remapping moves a mark down
when a newline is inserted before its line, keeps it on the original line
when that line is split, and removes it when its line is deleted. Style runs
remain sorted, non-overlapping half-open spans.

The library paints the marker and line-number gutter on every backend. A
backend may combine that gutter with a native multiline widget when it can
preserve the portable document and overlays; otherwise it provides a
keyboard-focusable, toolkit-themed painted editor through its normal event
loop. The shared painted path renders visible source rows, current-line and
selection surfaces, style runs, diagnostic marks, caret, and a themed
completion list. Its painted viewport supplies pointer hit geometry; clicking
a visible completion accepts that item. Enter accepts its active choice; Tab follows window traversal; the application
remains responsible for inserting the accepted item. Platform input translation must preserve scalar boundaries
and route standard clipboard and undo keys through the public commands.
An unset `code_theme::current_line` is a native selected-row surface, and all
text fragments on that row use the corresponding selected-text role. A
backend must not place normal syntax ink on a selection color with inadequate
contrast. An explicit current-line color remains an application override and
retains syntax-specific foregrounds.

Lexing and language intelligence are application services. `code_lexer`
returns validated `style_run` overlays for a dirty byte range; an exception
falls back to the default style without making the buffer uneditable.
Completion items are application-supplied and Up/Down, Enter, and Escape
navigate, accept, and dismiss the overlay. A gutter click reports a line; the
application decides whether that action changes a breakpoint. Native does not
embed a language server, debugger, third-party editor, RTF, or HTML buffer.

Tests must cover canonical lines, Unicode boundaries, load/save translation,
malformed-input repair, undo/redo, marker and overlay remapping, cached public
properties, signals, completion commands, and live create/show/destroy on
each supported backend.

## 15. Classic trees

Internal implementation: [tree patterns](../manuals/book-of-native/PATTERNS-TREE-VIEW.md).

`tree_view` is the owned, single-selection hierarchy control. It remains
separate from the flat text-only `list`, spatial `icon_view`, and model-backed
multi-column `table_view`. Each `tree_view_item` owns its descendant values,
retains an optional `shared_ptr<const img>`, and has a unique non-zero stable
`tree_item_id`. Native row indexes, pointers, item handles, and toolkit object
identity never cross the public API.

Expansion is view state stored on each item. Flattened visible rows contain a
stable ID and depth, and include descendants only while every ancestor is
expanded. Collapsing a branch containing the selected descendant moves the
selection to that branch, so keyboard focus never remains on a hidden row.
Replacing items preserves selection by stable ID when that item still exists;
removing a branch removes all descendants and clears descendant selection.

Programmatic item, selection, expansion, image-size, line-visibility,
border-visibility, presentation, and scroll changes update a created native control without
emitting action signals. Backend selection, disclosure, and activation update
the portable cache first and emit exactly one `on_selection_change`,
`on_expanded_change`, or `on_item_activate` signal. Disabled items remain
visible but cannot be
selected, expanded by user input, or activated.

Up and Down move over visible enabled rows; Home and End choose enabled
endpoints; Page Up and Page Down move by a viewport. Left collapses an open
branch or selects its parent. Right expands a closed branch or selects its
first enabled child. Space toggles a branch and Enter activates it. A classic
row double click performs the platform's branch action and emits activation.
Pointer disclosure hit testing is distinct from row selection.

Repainting a tree with unchanged row metrics preserves its scroll offset,
including when the selected item is outside the viewport. Selection or
navigation may reveal an item; reapplying unchanged theme metrics must not
undo manual scrolling. A row-height change may reveal the selected item
after reclamping the viewport to its new content range.

Windows uses `WC_TREEVIEW`, macOS uses `NSOutlineView`, and Haiku uses
`BOutlineListView`. OpenMotif uses one `XmContainer` outline implementation
for both presentations. The default CDE presentation uses flat
`XmIconGadget` entries; `three_dimensional` changes native gadget relief
without switching to a second painted control. Stable IDs, portable images,
and expansion state are adapted to native gadgets, while `XmContainer` owns
selection, disclosure, keyboard interaction, layout, and scrolling. Athena,
XView, WINGs, SDL2, and GEM use their toolkit-owned focus and event paths with
the shared semantic selection, disclosure, focus, connector, image, and
scrollbar painter because they have no adequate interactive outline widget.
Athena replaces the scrollbar painter with stock Xaw `Scrollbar` children
for trees, icon grids, tables and canvases. Peer-owned range adapters map
native callbacks into portable scroll hooks; native children own track
painting, stippled thumbs and grabs, with no duplicate themed parts beneath.
Every library-painted collection scrollbar uses the same classic arrow,
trough, and gripped-thumb composition as a painted table. Its arrow and page
areas scroll immediately, and a backend with pointer input must keep thumb
capture active until release so dragging remains responsive outside the
track. The flat Motif `list` is hosted by an `XmScrolledWindow`; Motif icon
views and both tree presentations use `XmContainer` with toolkit-owned
automatic scrollbars. Both table data modes use the same buffered viewport
and native `XmScrollBar` peers. Scrollbar value callbacks update portable
scroll state without synthesizing selection or activation.
Connector visibility remains an explicit portable tree property and defaults
off on every backend. Indentation and the platform's compact right/down
disclosure indicator express hierarchy unless an application enables classic
branches. Selected rows use the selection-text color and never carry an opaque
resource-paper rectangle on painted backends.
The complete tree border is visible by default and can be disabled with
`set_border_visible(false)`. Painted backends draw it after rows and scrollbars;
native outline backends map it to their native scroll-view or client-edge frame.
Every path uses its backend theme metrics and native drawing resources.

Tests must cover unique IDs, recursive ownership, visible flattening,
selection preservation and removal, disclosure hit testing, disabled rows,
classic keyboard navigation, scrolling, programmatic silence, exact
user-action signal counts, and live create/show/destroy on every backend.

## 16. Split views and tabs

`split_view` is a two-pane child control. It borrows exactly two uncreated
`wnd` objects, owns neither, and detaches both when destroyed. Orientation,
ratio, pane minimums, and separator extent are backend-neutral cached state.
Programmatic changes are signal-silent; a native or pointer drag updates the
ratio first and then emits one `on_ratio_change` notification.

Backends use their actual container widget where one exists: Athena Xaw
`Paned`, Haiku `BSplitView`, Motif `XmPanedWindow`, AppKit `NSSplitView`, and
Window Maker `WMSplitView`. The Xaw and Motif adapters map portable minimums
and ratios to native pane constraints. Motif keeps its native sash; Xaw uses
the full background-colored separator for captured live dragging, disabling
XOR grips and committing both pane sizes through public constraint/refigure
APIs. A small normally painted centered grip identifies the live strip.
Xaw's private Form pane hosts keep native child borders intact;
applications still supply two ordinary controls without wrapper panels.
Window Maker observes native WINGs pane-size changes,
updates the portable ratio after the current native dispatch, and then fits
both borrowed child controls to the exact dimensions granted to their pane
hosts, rather than deriving a second approximation from the portable divider
size. This preserves all four control borders after creation, resize, and
dragging. Backends without a general-purpose stock splitter use a native child
host and the shared separator interaction without introducing top-level
window management.

An emulated split backend must paint the split host before its pane children,
register the divider for root-relative hit testing, and retain pointer capture
until release so dragging continues beyond the narrow divider. Horizontal
splits use the horizontal-resize cursor and vertical splits use the
vertical-resize cursor.

`tab_view` independently borrows any number of page windows and creates only
the selected page. Its top, bottom, left, and right placement remains a pure
C++ model property; side labels use directional rotation. Native
implementations use the platform tab control where its placement and label
direction satisfy that contract,
including Motif `XmNotebook`, Haiku `BTabView`, AppKit `NSTabView`, Win32 tab
common controls, and Window Maker `WMTabView`. A backend wrapper may provide a
page-local content host, but it must remain below the public API boundary.
AppKit uses each `NSTabViewItem`'s own view hierarchy, not an overlay or
button-based substitute. Both AppKit tab pages and split panes fill the
dimensions allocated by their native container; the backend reports those
dimensions back to the portable cache. Native divider thickness and tab
appearance remain system-owned, with no extra painted separator.
Library-painted tabs accept a nonzero optional pixel band height through
`set_tab_height()`; clearing it restores the theme. Side placement uses that
value as the band width. Changing it relayouts pages without selection events;
native widget dimensions remain system-owned.
Library-painted tabs overlap the adjoining page edge by one device pixel when
selected. The page frame or strip-only separator paints first, preventing a
gap on any of the four tab placements. Bottom and right selected tabs must
retain one shared page-edge line so their joining edge matches selected top
and left tabs. An inactive tab does not repaint that
shared joining edge unless the native frame would otherwise leave two
adjacent edge lines; Window Maker bottom and right tabs suppress the redundant
tab closure, retain the page highlight alone, and shadow the inactive free
edge. When the page frame is visible,
the first painted tab's leading cross-axis edge aligns with the corresponding
page frame edge; strip-only tabs remain flush with the complete control edge.
X11's monochrome tabs have a white selected face with black text and no line
at the selected page join. Their host owns the page frame; a native List used
as a page suppresses its redundant enclosure so it cannot close that join.

Split views and tabs compose normally and may be placed by any layout manager.
Neither control creates floating windows, persists layouts, draws drop targets,
or changes top-level ownership. Tests cover borrowed lifetime, minimum geometry,
orientation, programmatic silence, user event counts, and native
create/show/destroy transitions.
## 17. Input controls, standard dialogs, and non-client chrome

### Portable resource packs

`resources` owns named, explicitly typed byte variants. The type is metadata,
never inferred from a dotted name. Shared core code reads/writes versioned,
bounded, little-endian binary packs and compiles strict UTF-8 JSON manifests.
`tools/rc` uses this public API; it contains no private duplicate pack writer.
File paths use `std::filesystem::path` and contents use standard streams.
Embedded spans decode to owned entries without extraction. Native handles
and toolkit types remain outside the public resource interface.

Every serialized resource name has exactly one unqualified default; duplicate
selectors and mixed types are errors. Lookup excludes foreign platform/toolkit
selectors, then ranks color, toolkit, platform, theme and pixel size, with
stable insertion-order ties. CMake supplies platform/toolkit identity and the
current drawing policy (monochrome on X11; colour on GEMix); v1 does not probe live theme,
DPI or display depth. An explicit portable context supports those caller
choices. Unknown names fail explicitly. Returned entries are borrowed from
the owning container. The v1 API stores bytes; image decoding and control
lifecycle remain separate. Full format and ranking details are maintained in
[Resource packs](../manuals/book-of-native/RESOURCES.md).

### Controls, dialogs and chrome

The public input, filesystem-resource, and chrome API consists of `combo_box`,
the `list_box` alias, `file_icon`, `special_directory`, `directory_dialog`,
`message_box`, `non_client`, `ruler`, `status_bar`, and `tab_strip`.
Headers remain pure C++ and are exported through `include/native.h`. Portable
state and fallback behavior live in `lib/native/`; native widget creation,
dialog presentation, and event routing remain in the matching platform or
toolkit directory.

Single-line text edits, selection-only and editable combos, and date/time
pickers share a 24-pixel construction default. Creation and live geometry
updates resolve their actual height through `theme::get_text_edit_height()`.
Native widget font, alignment and padding metrics center text within that
height; popup content does not enlarge the closed field. Native controls and
native dropdown indicators remain authoritative for each backend.

`combo_box` caches its UTF-8 item model, selected index, complete displayed
text, and editable/selection-only style. Programmatic changes do not emit
user-action signals. Backends must update the cache before invoking the
virtual native event hook. The base hooks emit the public signals. A backend
with a native combo widget must use it; a toolkit without one composes its
standard text, menu, or choice widgets. Backend-owned emulation must reuse the
backend theme and input dispatcher.

Window Maker composes its editable mode from a native `WMTextField` and
`WMPopUpButton`. The arrow-only popup button is inset inside the field's right
edge; it must not sit beside, enlarge, or extend beyond the text control. The
native popup menu still spans the complete combo width. X Shape may expose
only the arrow region of the full-width WINGs button so its visible and popup
geometry can satisfy both requirements. The disclosure glyph is centered
within the exposed inset button in both pressed and released states.

An emulated combo uses a compact filled downward arrow on a content-colored
button. Its popup opens below when space permits and above otherwise, paints
over ordinary siblings, and
receives hit testing before every ordinary sibling even when their bounds
overlap. It consumes the outside click that dismisses it. A selection-only
field opens from the field or arrow; an editable field keeps ordinary text
focus when its text area is clicked and opens only from its arrow button. The
arrow-button paint must not erase the combo's outer border. SDL2's fully owner-drawn
editable combo opens from either its text or arrow while retaining text-input
focus. Its open popup tracks the pointer and highlights only the row currently
under it, returning to the selected-row highlight when the pointer leaves.

`list_box` is an alias of `list`, not a second list implementation. This keeps
selection semantics, native widgets, drawing extension points, and event
hooks identical.

`settings_sidebar` combines native settings navigation with a borrowed page
host. `settings_page` descriptors carry positive unique command IDs, UTF-8
titles, optional shared `img` values, section labels and enabled state.
`operator<<` and `add_item()` accept the same descriptor. Selection is by
stable ID; zero means no selected page. Setters, removal and automatic
selection repair are silent; a distinct enabled user selection emits
`on_selection_change` after updating the cache and selected page.
Pages must be uncreated when added and outlive the sidebar, or be removed
before deletion. They are parented to the sidebar but never deleted by it.
Inactive page resources are destroyed; recreation preserves their C++ state
and emits the ordinary create event so applications recreate their children.
Removing a page destroys its resource and detaches its parent. Navigation
width and page bounds remain portable logical geometry.

Optional search is initially hidden. `set_search_visible(true)` exposes a
single-line UTF-8 query editor. `set_search_text()` filters page titles and
section names using the shared case-insensitive substring matcher. Filtering
never changes selection or destroys the active page, including when no row
matches. Hiding search suspends filtering and retains the query. Setters stay
silent; native edits update presentation before `on_search_change`.
macOS uses `NSSearchField`, an `NSOutlineView` source list and native sidebar
material. Windows uses WinUI 3 `NavigationView` with optional `AutoSuggestBox`
inside a private XAML island; other adapters compose their existing text
editor with navigation. Island state and runtime types stay behind the opaque
peer. Native events are detached and islands closed before parent resource
destruction; deferred selection/search callbacks check resource generation.

The elementary backend uses `GraniteSettingsSidebar`; Windows uses the
actual WinUI navigation control. Other backends prefer
their native image tree or text list. Athena uses native Label headings and
Toggle item rows; XView and WINGs use native text lists rather than their
library-painted trees. XView retains optional images without displaying them;
WINGs uses the native list's row callback for optional icons and fixed bold
category labels, with compact indentation and no collapse affordance. SDL2/GEM reuse their existing
themed navigation. Backend adaptation state belongs to the window's peer.

`date` and `time_of_day` are pure C++ civil values, without time zones or
native date epochs. Dates use the Gregorian calendar and the common
1601..9999 range; times cover 00:00:00..23:59:59. `date_picker` accepts an
inclusive range, explicit excluded dates, excluded weekdays and an optional
application predicate. This permits application-defined holidays without
assuming a country or calendar service. `time_picker` supports inclusive
same-day limits, minute steps dividing 60, optional seconds editing and an
application predicate. Hidden seconds remain part of the cached value.

Programmatic value setters reject unavailable values with `invalid_argument`
and emit nothing. Rule changes preserve the current value, including when it
becomes unavailable; `get_valid()` reports this state. Native proposals pass
the same rules, restore the cached native value on rejection, and emit
`on_rejected` without changing the cache. Distinct accepted proposals update
the cache before `on_change`. Predicates run synchronously on the UI thread,
must be pure, and are treated as unavailable if they throw. Native one-minute
stepper moves advance by the configured minute step before validation.

Dedicated platform widgets take precedence: Granite date/time pickers,
AppKit `NSDatePicker` at its intrinsic compact size (with an explicit native
calendar button and calendar popover for dates), Win32 date/time common controls, and Haiku's installed
shared-kit `DateEdit`/`TimeEdit`. Generic GTK uses `GtkCalendar` in a popover
and spin fields inside linked editable-entry/menu-button controls. Athena
reuses its native editable-combo field with a calendar made of native
Toggle/Command/Label widgets, or two native time-step buttons. Excluded calendar
dates use native insensitive buttons. SDL extends its existing editable
combo/editor with a themed calendar popup or paired time-step buttons;
its fields share the standard input height and shared availability checks.
OPEN LOOK extends its native editable combo with a Panel-button calendar or
paired native image buttons, using dot date separators and colon time separators.
Toolkits without a dedicated picker compose their
existing choice controls; they must not add a second painted calendar.
Availability is enforced even when a native calendar cannot gray individual
dates. GTK marks unavailable days; composed date fields omit them.

`file_icon` owns one exact-size PNG byte sequence for a
`std::filesystem::path`. `from_path()` uses standard filesystem metadata to
select file or directory behavior; `for_file()` and `for_directory()` provide
an explicit type for a path that may not exist. A backend first asks its
system icon service for the path or file type, renders the result at the
requested square size, and encodes it as PNG. If no native image is available,
shared code scales its attributed generic file or folder PNG and records
that fallback in `file_icon_source`. Native handle and bitmap types never
cross the private backend boundary.

`special_directory` is a process-owned snapshot of semantic system locations
expressed as `std::filesystem::path`. `detect()` refreshes it; `count()`,
`at()`, and `find()` address the latest snapshot. Roles include home, desktop,
documents, downloads, media, public/templates, applications, fonts,
configuration, application data, cache, and temporary storage. A backend
reports only locations its operating system can identify; shared code adds
the standard temporary directory and normalizes paths without creating them.
Each entry obtains its icon through the same `file_icon` contract.
The configuration location means the user's settings folder: XDG config home
on Linux (also GEMix), Roaming AppData on Windows, Library/Preferences on
macOS, and B_USER_SETTINGS_DIRECTORY on Haiku. Folder discovery neither
creates directories nor serializes application settings.

`configuration<T>` provides persistent preferences independently of windows
and toolkits. Each binding captures the application name from `app::get_name()`:
by default, the filename in `argv[0]`, including its extension. Applications can
call `app::set_name()` before binding settings to choose a stable name instead.
There is no public configuration-store class. Changing the application name
affects future bindings only. Setting keys contain at most 255 lowercase ASCII
bytes and 16 nonempty dot-separated segments, using letters, digits, hyphens and
underscores. Construction validates but performs no settings read or write.
Implicit conversion and `get_value()` return owning values. Assignment persists
immediately; destruction never writes. Missing keys use the constructor default;
malformed data, incompatible types, out-of-range numbers and I/O failures throw.
Supported categories are UTF-8 string, bool, signed-64-bit-range integers and
finite floating values, with checked conversion to the bound C++ scalar type.

Each binding has a monotonic read timeout, defaulting to zero (read the backend
every time). Positive timeouts reuse a successful read or write until elapsed;
cache hits never extend it. `reload()` bypasses the cache; `set_timeout()` and
`reset()` invalidate it. Negative timeouts fail. Failed reads invalidate cached
values and throw; failed writes do not update the cache. Copy construction shares
a binding and its cache; assignment between bindings copies the value into the
destination key. No mutable references or native handles escape the API.

Platform adapters own settings policy: XDG config home and ordered system
fallbacks on Linux (including GEMix), native flattened `BMessage` in Haiku's
user settings directory, HKCU registry values on Windows, and Core Foundation
preferences on macOS. Shared binding locks serialize cache access; process locks
serialize backend operations. File adapters coordinate writers through stable
advisory locks, reload/merge after locking, and publish same-filesystem temporary
files with `std::filesystem::rename` and standard streams. OS service adapters
use native persistence APIs. The API promises neither multi-key transactions
nor cross-process cache notifications. See [Persistent configuration](../manuals/book-of-native/CONFIGURATION.md)
for formats, limits, error behavior and verification.

The Haiku status-strip painter follows the compact system `StatusView`
convention and uses `BControlLook` for its background. Do not substitute
`BStatusBar`: that class represents progress state and has different layout
and painting semantics. Its platform theme height aligns its top edge with the
titled-window resize marker; this is distinct from the smaller scrollbar
extent. The root Haiku canvas owns background clearing and must request a
complete update when a resize moves non-client strips.

Native non-client peers must preserve the same in-host edge reservation; they
must not ask a top-level layout manager to reserve a second strip. Windows
maps `status_bar` parts to the common-controls `STATUSCLASSNAME` child with
`SB_SETPARTS` and `SB_SETTEXT`, while portable code retains part text, order,
widths, visibility, and reserved geometry. The Windows peer stays above child
controls in sibling Z order, with sibling clipping enabled, so oversized
controls cannot paint or receive input over its reserved strip after resize.
XView frame footers and Motif's
`XmNmessageWindow` remain unsuitable for this contract because both alter the
outer content geometry. A backend with no exact peer keeps the themed painter.

`directory_dialog` shares `file_dialog`'s logical modal lifecycle and accepted
path storage. It must invoke the platform's standard folder chooser or folder
mode. `open_file_dialog` and `save_file_dialog` remain the standard file APIs.
Unsupported optional multiple selection may reduce to one accepted path, but
the backend must not substitute an application-painted chooser when its
platform supplies a standard one.

SDL2 consistently uses Native's themed, keyboard-aware C++ filesystem browser
for file open, file save, and folder selection. The shared shell provides a
compact Places table populated from detected special directories, real PNG
file/folder icons, icon-only back/forward/up history, and a clickable
horizontal breadcrumb. Double-clicking the breadcrumb toggles direct location
editing in the same bounds; double-clicking the editor restores the
breadcrumb without discarding uncommitted text, and Ctrl+L also enters direct
editing. Entries occupy a multi-column
Name/Type/Size table with a continuous, draggable classic scrollbar and no
pagination; file modes add a separate filename field. A single click selects;
a double click enters a folder or accepts an existing file. The primary action
validates the mode-specific selection. The browser applies open filters,
appends a save extension before overwrite validation, and restores its owner
after either result.

`message_box::show()` is synchronous and owner-modal. It maps the requested
one-, two-, or three-button set and semantic icon to the platform alert and
returns a typed `message_box_result`. Closing the native alert maps to
`cancel` when the button set includes Cancel and otherwise to `none`.
SDL2 implements that alert as a library-owned modal window so its control font,
panel background, semantic icon, and real `button` controls match the rest of
the SDL window. SDL2 uses an attributed, embedded PNG badge set for
information, warning, error, and question requests; no font glyph or
procedural approximation participates in those symbols. Window Maker places
the same attributed semantic badge in its native WINGs alert, retains the
native fonts, layout, and buttons, and sets the requested title on the native
frame. SDL's nested wait continues painting and dispatching dialog input and
restores owner focus before returning.

A `non_client` object is application-owned and attaches non-owningly to one
`wnd`. Every visible strip reserves a non-negative extent at one window edge
of its host's chrome area, not of the raw window bounds, so a host that owns
its own edge furniture keeps its strips inside that furniture.
`wnd::get_client_bounds()` returns the remaining host-relative rectangle, and
layout managers must receive that rectangle. Visibility, extent, attachment,
detachment, and window resize must trigger layout and paint updates without
moving the top-level native frame.

Ruler paper uses `surface_kind::ruler`; the shared corner of perpendicular
rulers uses `surface_kind::ruler_corner`, painted before the strips. Other
backends retain header/panel defaults. OpenMotif uses native menu-bar ruler
paper including the corner, independently of table and accordion headers.
Ruler ticks, labels, edges and tracking marks use the menu foreground.

Rulers may occupy all four edges. Orientation follows the edge. Origins,
units-per-pixel, and positive minor/major intervals are finite doubles.
Optional pointer tracking uses host-relative motion, updates the cached value,
and emits once per changed ruler pixel. Status bars occupy the bottom edge,
while side non-client strips stop above them. GEM detects legacy four-pixel
compact borders and excludes their inner bottom/right frame rule from the
client area. Plain one-pixel SDK borders need no such adjustment. The inverse
outer-size conversion preserves requested client dimensions in both cases.
Window status bars span that client width without a corner cutout; AES owns
frame rendering, and removing an SDK gutter requires an SDK correction.
Status bars precede all other bottom strips in edge reservation, independent
of attachment order, so bottom toolbars sit above them. Changing a status bar
to another edge is invalid; toolbars retain their four-edge docking contract.
`status_bar(owner, content_canvas, height)` associates a document footer with
its scrolling content. GEM chooses the canvas as the docking host, placing
the strip above the horizontal scrollbar and before the vertical scrollbar.
Other backends choose the outer owner. The existing owner-only constructor
keeps its original host everywhere. Both objects must outlive the bar and the
application parents the canvas under owner; `get_owner()` reports the selected
host. Use `theme::get_status_bar_height()` after window creation to size the
bar from native metrics, rather than an application constant.

Status bars divide their width into fixed parts and equal shares of remaining
flexible parts. Painted status strips and their parts use the panel/chrome
surface rather than the white editable-content surface; part edges remain
visually distinct through the active theme's highlight and shadow roles.

A `tab_strip` is a labeled strip at any edge of any host that owns no pages:
its tabs select what one content window shows, where `tab_view` would need a
page window per tab. It is painted by shared code on every backend. A press
selects a tab and emits `on_selection_change`; a double click on the selected
tab emits `on_activate`; `set_items` and `set_selected_index` are silent and
selecting scrolls the tab into view. Tabs past the strip's end are out of view,
never clipped, so each visible label is whole.

A `password_edit` is a single-line secret field painted by shared code on every
backend, because toolkit fields differ in whether they can mask at all. It is a
`canvas`, so typing reaches it through the path every backend already routes:
`on_native_text_input` appends and refuses control characters, Backspace removes
one character and Ctrl+V pastes without line ends. It offers no selection, copy
or reveal, `on_change` fires for user edits only, `set_text` is silent, and the
destructor overwrites the value.

The complete default rendering must occur inside each protected virtual draw
stage. Derived classes may replace a stage or call its base implementation and
augment it; no owner-draw pass may repaint the default afterward. Rulers expose
background, tick, label, and tracker stages. Status bars expose background and
part stages. Tab strips expose background and tab stages. The painting uses the graphics context of the active paint event
and the current backend theme.

Vision exposes the combined demonstration through **Window -> Input and
window chrome**. Portable tests cover pre-create state, silent programmatic
updates, native event ordering, edge reservation, relayout, and ruler
tracking; Docker builds compile every backend implementation.

### Compact property grids and edge toolbars

`property_grid` is a concrete `panel` with typed, uniquely identified rows.
`property_kind` selects text, finite double, boolean, a string constrained
to a choice list, or a custom-content dropdown. The owned model uses `property_value`; replacing the model
validates all rows before publishing it. `set_value()` is silent, while a
valid changed user value emits one `property_change` after updating the model.
Read-only rows reject user edits. The default row height is the control font
height plus six pixels. Separate canvas regions supply labels, outer frame edges, and the right-hand
scrollbar; standard text/check/combo editors occupy the remaining panel area.
The outer right frame has its own strip outside the scrollbar's client and
non-client painting, so scrolling cannot erase that edge.
Painting surfaces never overlap editors, including on toolkits with flattened
child hosting. Labels and value fields use the control-host background. Only
fully visible rows allocate native editor resources. Scrolling and recreation preserve committed values.

`property_kind::drop_down` uses a `property_drop_down` descriptor with a
value-to-text converter, content size, and factory returning an uncreated
`wnd`. The grid owns, parents, sizes, creates, and shows that content in an
owned titleless popup with a Cancel action. A panel or canvas can own arbitrary
child controls. The factory receives the current value and a commit callback;
commits close the popup and validate/update the model after native dispatch.
`property_value` also accepts `std::any` for application-defined types. Such
values have no generic equality operation, so each accepted custom commit
emits a change. Closing, scrolling, or destroying the source row cancels
uncommitted edits; callbacks retained after row destruction do nothing.

`toolbar` is an application-owned `non_client` with an owned canvas input
surface. Any number of bars attach to any `window_edge`, in attachment order.
Window creation synchronizes internal non-client resources after the public
create notification, independently of a handler consuming that signal. The
paint pass must not create toolbar children. The surface participates in
child lifetime and hit testing but is excluded
from the owner's ordinary layout manager. Toolbar buttons use the active
main-menu background and `draw_toolbar_button()` primitive, without submenu arrows.
Exact stock macOS bars instead host flexible-height native flat `NSButton` tools
and `NSBox` separators in that peer. Configuration synchronizes these children;
painting only queries their presence. This preserves arbitrary edge placement
and multiple bars, which the single titlebar-owned `NSToolbar` cannot represent.
Derived toolbar painting remains available. Tools may be momentary, independent
toggles, exclusive members of a named group, or separators. Exclusive groups
are local to each bar; selecting a member clears its peers before emitting
one `tool_command`. Programmatic changes are silent. Releasing outside the
pressed tool cancels activation. Items borrow immutable images through shared
ownership; `set_icon_size()` supports 16x16, 24x24, and 32x32 (and other positive
sizes). Changing the image size grows or shrinks the strip while retaining its padding
(at least four pixels), and repositions neighboring bars. The image and label share a centered
content group and vertical midpoint; alpha-transparent image pixels preserve
the menu background. Text measurement uses the font without opening a child
graphics context. Tools exceeding the available
strip length are clipped; applications can place additional tools on another
bar. These controls extend Section 17 without exposing native widget types.

Control adaptation details: native picker fields retain preferred dimensions
inside their portable bounds. Settings search occupies the navigation width,
with a native search field or a text field and magnifier. Property-grid row
heights accommodate native editors and use a light dotted internal grid.
GTK clipboard stream reads must remain asynchronous while servicing the main
context; synchronous reads can deadlock a local content provider. Clipboard
commands check resource lifetime again after this event delivery.

Visible-owner macOS message boxes use native NSAlert sheets, preserving the
synchronous result while AppKit attaches and positions the alert on its owner.
While it waits, the call dequeues and dispatches AppKit events itself, as
`-[NSApplication run]` does; running the run loop alone would only queue
clicks and keys, so the sheet could never be answered. The sheet blocks only
its owner. A hidden owner uses AppKit application-modal presentation.

AppKit date/time peers use the standard native text-field height and adaptive
control background. Their native alignment rectangles center text and
accessories vertically. Dates compose a text-only editor and calendar action
without a stepper; times retain the native editor/stepper within that bezel.
Native toolbar feedback must grow with configured icon sizes.
A stock button with no border sides disables its complete native bezel rather
than retaining rounded corner fragments from a partial-edge clip.


### Recent input and chrome acceptance (2026-11-06)

Canvas text delivered separately from a physical press must respect that
press's consumed result. Focus/reset clears pending text suppression; SDL
programmatic canvas focus starts text input, and Windows dispatches a canvas
press before deciding whether to translate it into WM_CHAR.

Non-client strips receive silent `pointer_cancel()` on owner cancellation,
owner native destruction, hiding or edge changes. Rulers end pending drags
without a completion notification on cancellation. A normal release commits
its final snapped value before emitting the finished marker event.

A toolbar borrows hosted controls, which must outlive the toolbar. Removing a
control descriptor destroys and detaches its native child while preserving
its C++ values. Changing between native-button and hosted-control layouts
recreates the internal canvas, retiring obsolete native buttons. Duplicate
control pointers and controls already created under another parent are
rejected. Hosted controls never act as sticky toolbar commands.

## 18. Structural containers

`panel` is a concrete, empty child `wnd` whose purpose is to parent and lay out
other windows. Its header is `include/native/panel.h` and is exported through
`include/native.h`. It adds no collection API: child registration, ownership,
geometry, and layout are the inherited `wnd` facilities. Children call
`set_parent()`, the panel owns a `layout_manager` through `set_layout()`, and
`get_client_bounds()` remains the layout region after non-client edges.

A panel is a child container, never a top-level window. The caller owns the
panel and every child; the panel only borrows children through the existing
parent relationship. Destroying a panel destroys the native resources of
created children without deleting their C++ objects. Reparenting follows
`wnd::set_parent()` validation, including cycle rejection.

`panel::create()` creates only the panel's own backend host and is idempotent.
It must establish the backend parent binding and set `get_created()` before
emitting `on_wnd_create`, so that handler can create children. `show()` shows
only the panel; `destroy()` is idempotent and releases created child resources
through the inherited destruction path. A panel never creates or shows a
registered child implicitly, because it cannot know whether that child should
start visible.

A panel is visually empty: no caption, border, bevel, focus ring, or padding,
and it is not keyboard-focusable merely by existing. Exposed panel space shows
the backend's ordinary themed container background and must not retain stale
pixels. Visible children receive hit-tested pointer input before the panel, an
event consumed by a child is not delivered again as a panel event, and empty
panel space activates nothing. Inherited pointer signals may report otherwise
unconsumed empty-space events; the panel adds no semantic action signal.

A panel and a `canvas` are distinct, unrelated siblings below `wnd`.
Inheritance must not be used to merge their roles: a panel hosts controls and a
canvas draws application content.

## 19. Paintable child surfaces

`app_wnd::set_scroll_content(canvas *)` associates one direct-child document
canvas before window creation. The association is non-owning and is cleared
when either object is destroyed; pass null before creation to remove it.
Applications use this same call on every platform. Backend adapters choose
frame scrollbars or the existing canvas implementation.

GEM creates real AES window arrows and sliders for enabled axes. `automatic`
and `always` both retain those frame axes; `never` omits an axis. Configure
policies before creating the window. AES determines their dimensions and
handles mouse tracking; Native maps `WM_ARROWED`, `WM_HSLID` and `WM_VSLID`
to the canvas range and `on_scroll`. Programmatic changes remain silent and
publish slider sizes/positions using the 0..1000 AES protocol. The canvas
reserves no duplicate track or corner space. Its status bar ends at the AES
work-area edge, directly above the native bottom track. Nested/unassociated
canvases retain their internal scrollbars. OPEN LOOK places real XView
`Scrollbar` objects in every canvas's reserved tracks instead of painting
them. Other backends retain their existing canvas controls and geometry
through the default adapter.

`canvas::get_window_scrollbars()` reports whether the frame owns scrolling.
The axis visibility getters include frame bars; `get_client_bounds()` always
excludes only chrome inside the canvas. Drawers continue using the same
content bounds, scroll position, paint and input API.


`canvas` is a concrete child `wnd` whose entire client viewport is owned by
application painting, together with optional horizontal and vertical
scrollbars. Its header is `include/native/canvas.h`. It uses the signals
already defined by `wnd` — `on_wnd_paint`, `on_mouse_move`, `on_mouse_click`,
`on_mouse_wheel`, and the lifecycle and geometry signals — and adds only
`on_scroll`. A canvas is not a general child-control host.

`scrollbar_policy` is the shared control concept declared in
`include/native/scrollbar.h`; `canvas` and `table_view` use that one
definition.

Content bounds are half-open and expressed in signed 32-bit content pixels
through `canvas_content_bounds`, independent of `coord` and `dim`. A negative
origin is valid. The scroll position identifies the content coordinate mapped
to the viewport's leading edge. Given content interval `[origin, origin + span)`
and viewport span `page`, the valid interval is
`[origin, max(origin, origin + span - page)]`; empty content uses position
zero. Bounds arithmetic must be checked and must not wrap.

The default policy on each axis is `automatic`, which shows a scrollbar only
when the content cannot fit the available viewport. `always` reserves the
themed extent and draws an inactive scrollbar disabled. `never` neither
reserves nor draws one, and does not disable programmatic scrolling. Because
one scrollbar shrinks the other axis, automatic visibility must be evaluated
until neither decision changes.

Scrollbars reserve the outermost canvas edges. `wnd::get_chrome_bounds()` is
the protected hook a control overrides to declare such reservations; non-client
strips stack inside the returned area, so a ruler stops at a visible scrollbar
rather than running under it. `get_client_bounds()` is therefore the drawable
viewport after both scrollbars and rulers, and scrollbar tracks are never
included in application paint bounds.

`set_scroll_position()` clamps, invalidates on a change, and emits nothing.
A backend scrollbar action calls `on_native_scroll()` with an absolute content
position; that function clamps, stores, invalidates, and emits `on_scroll`
exactly once when the effective position changed. Wheel input over a movable
axis scrolls it, and the normalized `on_mouse_wheel` event is still emitted
exactly once. Thumb size and position represent the viewport inside the full
32-bit range and must let both endpoints be reached exactly. A portable canvas
scrollbar carries the same parts as every other portable scrollbar: a decrement
and an increment arrow button, the page trough between them, and the thumb that
travels inside that trough. Each square button is as long as the bar is thick
and never longer than half of it, so a short bar keeps both buttons and loses
only trough. An arrow steps one themed line height, the trough pages by the
viewport span, and every part draws its own hot and pressed state. Scrollbar
appearance, hit geometry, minimum thumb size, and extents come from theme
metrics and `theme::draw_scrollbar_part`, or the backend's actual scrollbar
widget in the same reserved geometry. Native range adaptation must preserve
the exact endpoints and must not leak native types into the public contract.

One backend paint notification dispatches exactly one logical
`wnd_paint_event`. The supplied drawer is clipped to the viewport and must not
reach a sibling, the parent, a ruler, or a scrollbar track. The canvas adds no
border, label, focus ring, padding, or theme fill, and must not clear over
application output after the callback. Scrollbars and their corner filler are
control chrome, painted after non-client strips and never delegated to the
paint subscriber. Native does not translate the drawer by the scroll position;
paint rectangles and pointer positions stay viewport-local, and the subscriber
applies its own content transform.

Pointer actions inside scrollbar tracks, thumbs, and step controls are handled
as chrome and are not emitted as client mouse clicks. Every other pointer event
reaches the inherited `wnd` dispatch with canvas-local coordinates. Chrome owns
its pointer shape as well: `canvas` overrides `get_cursor_at()` so the cursor
the application selected applies to the client viewport, and scrollbars, their
corner filler, and non-client strips show the ordinary arrow.

## 20. Background delivery, PCM output, and child processes

Application work uses C++20 ownership and cancellation: normally
`std::jthread`, `std::stop_token` and stop-aware waits. Workers do not touch
windows, graphics, controls or signals. Keep an owning controller and ensure
completion never depends on UI dispatch. Joining a worker is a blocking
operation; perform potentially slow shutdown outside a window callback.

`ui_dispatch_scope` binds a created, borrowed `wnd` on the UI thread.
`ui_sender` is a copyable weak endpoint. `post()` admits bounded FIFO work,
returning accepted/full/closed; `post_latest()` replaces obsolete progress
with one pending slot. Admission is not guaranteed delivery. Scope close,
window destruction and recreation make stale callbacks inert. Dispatch uses
`app::post()`, never a second toolkit loop. Callbacks execute outside the
state mutex, at most sixteen per turn, with at most one latest update before
FIFO completion. New progress arriving during that update is deferred to the
next turn, so a slow redraw cannot repeatedly delay native input. Close drops captured payloads outside the mutex. Do not access
a receiver after callback-driven destruction. This is a small UI boundary,
not a thread pool, generic executor, coroutine runtime or scheduler.

`audio_out` configures exact-rate signed 16-bit mono/stereo interleaved PCM
and a total input-frame capacity. Construction validates but opens no device.
Explicit `open()` returns false for unavailable output. Queueing copies and
atomically accepts a whole block or rejects it, without waiting for space;
malformed frames throw. Occupancy includes native submitted audio, released
conservatively at completed buffer boundaries. Underflow is silence. State
and bounded storage belong to one opaque service peer. Device threads never
call application code. One producer may queue/query while output consumes;
serialize open, close and destruction against that producer. Stop/detach the
producer before close. Audio lifetime is independent of GUI-loop teardown.
OS adapters use ALSA for non-SDL Linux, WASAPI, CoreAudio AudioQueue and
Haiku BSoundPlayer; SDL has a private callback adapter. ALSA is loaded as an
optional runtime dependency; missing service/device means explicit failure,
not simulated successful output.

`process` owns one child and a private monitor, without toolkit dependency.
Executable/cwd values are filesystem paths; argument/environment strings
cross the OS encoding boundary privately. No implicit shell or native handles
enter the public API. Capture drains stdout/stderr concurrently, with a
per-stream byte bound and explicit truncation. This bounded capture API is
for helper results, not a lossless protocol transport. Stream policies also
allow discard/inherit. Input is disconnected. A thread-safe stop source
requests cancellation; POSIX sends SIGTERM then SIGKILL after the configured
timeout, Windows waits for a caller's cooperative protocol opportunity then
terminates the child. No descendant-tree ownership is promised. Always reap,
observe exit and release pipes, including failure and cancellation. `wait()`
and destruction join the monitor and are controller operations; use a worker
when closure could take time. Exit, signal, cancellation and launch failure
are distinct public result values.


## 21. Portable programmable image shaders

`shader_view` derives from `canvas` and reuses its backend host, hierarchy,
input and clipped image composition. Construction disables both scrollbars;
applications can still opt into inherited canvas chrome. It remains a drawing
leaf, not a container. Protected background/image stages implement the complete
default rendering before inherited paint subscribers and chrome. Shader effects
must not change pointer coordinates or surrounding control composition.

The `native-image-1` profile is a bounded CPU vector instruction language.
Its immutable packages execute on every backend without GPU acceleration.
The separate `native-glsl-1` profile executes original GLSL pass bodies using
an owned OpenGL 3.3 context; programs, textures and context stay private.
Offscreen context activation preserves the caller's graphics context and
restores it after work and failure. Re-entering the same active image context
is rejected; teardown must not unbind an unrelated caller context. Context
restoration failure must not trigger GL cleanup in the caller's context.
Capabilities describe the live renderer, rather than claiming acceleration
for every profile or backend. Linux execution is verified separately from
CPU-profile acceptance; other adapters retain their documented validation
limits. Native does not claim the original three-device GPU proposal's
release gate. There is no runtime translation framework or application
shader callback.

Haiku's optional adapter loads Mesa OSMesa dynamically and requests an OpenGL
3.3 core context. It renders through the software driver and existing image
compositor; it does not claim GPU acceleration. Native peers can nest in binding
order; retirement retains predecessor state until safe restoration. A foreign
Mesa context is rejected before its dispatch is changed, rather than treating
private BGLView state as an OSMesa object. Applications embedding another GL
client must release that binding before invoking Native GLSL. Missing runtime,
unsupported version or unavailable entry points use the ordinary diagnostic and
fallback contract. The reproduced Mesa 22.0.5 llvmpipe JIT fault is rejected
before drawing; launch with GALLIUM_DRIVER=softpipe on that runtime. The library
never changes the process environment to select a driver.

Packages own validated descriptors, exact parameter types/defaults/ranges and
ordered pass programs. Unknown format/profile versions, opcodes, uninitialized
registers, invalid defaults and forward current-frame dependencies fail decoding.
Previous-tick inputs require an explicitly retained pass. File access uses
C++ filesystem paths and streams. Decoding may occur on workers; view operations
are UI-thread operations. Setters cache portable values before creation and
getters expose them. `set_source()` copies pixels before returning.

Effect installation is transactional; failure preserves the previous package
and parameters. Accepted pre-create installation reports pending.
Resource creation and source-less installation remain pending until
the current effect has produced a successful output; creating a peer
alone must not report active execution. Peer-owned
outputs/history and weak generation-checked scheduling are discarded by native
resource teardown while cached source/package/properties survive recreation.
Runtime execution failure reports unavailable, emits one diagnostic through a
virtual hook, disables paced retries and incidental-expose execution, and applies an explicit original-image or
black require-effect fallback. A source/property change permits retry.

The CPU executor uses top-left normalized sampling, linear premultiplied float4
intermediates and final straight-alpha sRGB RGBA8 composition. Intermediate
float4 programs may explicitly store effect-private metadata, such as a history
mask in alpha; their final output must restore compositor color semantics. It supports
source/client-sized and reduced targets, nearest/linear edge-clamped sampling,
ordered current outputs and previous completed outputs. It must never sample
its current writable target. History advances only after a successful tick;
creation, geometry/source-dimension changes, explicit clear and gaps exceeding
250 ms reset it
to transparent black. Unchanged source-driven output is cached. Continuous
mode shares one stop-aware pacing clock and at most one pending UI invalidation
per view; workers never touch UI objects directly.

For `native-image-1`, decode/execute must enforce these bounds: one MiB package,
sixteen parameters, eight passes, 128 instructions/pass, 64 float4 registers
with writable indices 20..63, extents at most 4096, a conservative per-tick
allocation estimate at most 256 MiB and work at most 128 Mi vector instructions/tick.
Transactional replacement also retains the old installed output/history until
the candidate succeeds; their storage is additional to the candidate estimate. Arithmetic
invalidity/overflow has the defined result zero. CPU execution is synchronous;
limits are not frame-rate guarantees. Preserve Native's existing geometry and
window lifecycle rather than introducing device types into the public API.

The separate `native-glsl-1` decoder accepts up to eight MiB, sixteen
parameters and sixteen passes. It owns optional packaged textures and GLSL
uniform/sampler reflection. Current OpenGL targets are RGBA8; they do not
claim the CPU profile's float4 intermediate precision. Profile-specific
capabilities reflect the installed renderer immediately after a successful live
replacement. All source/viewport/target extents must fit both 4096 and the device
limit. Admission includes retained renderer storage, packaged CPU/GPU pixels,
new current/history targets, readback/old output and initialization staging,
within a conservative 256 MiB estimate. Every history edge is allocated before
any pass samples it; only a complete successful tick commits new history.

Vision's terminal demo executes attributed original GLSL CRT/blur pass bodies.
Earlier CPU material/effect packages remain test fixtures. Both keep upstream
source, license and adaptation provenance separate from the library. The component-wise `step(edge, value)` image opcode produces zero below
the edge and one otherwise, allowing portable masks without executable branches.


## Current implementation conformance

These requirements are normative. The 2026-10-15 working-tree review and
non-Amiga repairs are recorded with source evidence, regressions, narrow SDK
exceptions and acceptance limits in [ADJUST.md](../ADJUST.md). Passing builds
and regressions do not establish exhaustive-path conformance.

### Standard toolbar geometry and artwork

Application toolbars can use `theme::get_toolbar_height()` after their owner
is created. `theme::metrics` supplies the band height, outer toolbar padding
and hosted-control inset. GEM obtains its band from `gemctl_chrome_layout`,
the same routine used by Gemscape and Ted, and keeps 16x16 artwork unscaled
in full-band square slots. Toolkit declarations remain private.
Hosted items may opt into `tool_item::control_fill_width` to remove horizontal
control insets without changing vertical sizing or centering. The default is
false, retaining existing layout. Adjacent full-width fields can use the
existing per-control border sides to share a single dividing rule.
Hosted controls are created before placement and centered on the height they
keep, so a native minimum height cannot leave a control hanging downward.

`standard_icon(standard_icon_id)` returns shared immutable backend artwork or
null when no canonical icon exists. GEM supplies Ted's New, Open, Save, Save As,
Undo, Cut, Copy and Paste masks. GTK, AppKit and Windows supply all twelve
commands from the desktop's icon theme, SF Symbols or WinUI command glyph font.
Their artwork follows the appearance current at each request: theme
foreground for GTK symbolic icons, `labelColor` on macOS, and button text on
Windows. Backends without a desktop catalog return null; applications supply
fallbacks.
The imported artwork retains its GPL-2.0-or-later license separately from
Native's MIT sources; see `lib/native/third_party/ted/`.

Toolbar group rules use `theme::draw_toolbar_separator`; its default calls
`draw_separator`. GEM places this rule at the trailing edge of the gap to
preserve the visible square boundary of the next command slot. Other
separator uses retain their existing painting.

`theme::draw_toolbar_border(bounds, edge, sides)` finishes toolbar painting
after commands. The default adds nothing; GEM draws the content-facing rule
for the actual docking edge and honors the enabled border sides. Full-band
command painting must not erase this rule on bottom or right toolbars.

### Optional selection-only tabs (2026-11-10)

`tab_view::set_selection_only(true)` opts into labels that select content managed
outside the control. The default remains false: existing `add_item(title, wnd&)`
callers retain their borrowed-page creation, switching and destruction behavior.
Change the mode only while the control is empty and uncreated; an invalid change
throws `std::logic_error` without modifying its model. In selection-only mode,
`add_item(title)` creates a label and rejects page-taking overloads. `tab_item`
reports `has_content() == false`; `get_content()` throws rather than dereferencing
a missing page. `get_content_bounds()` is empty. Native toolkit page hosts may
still exist internally where the platform notebook requires them, but no
application page is created, destroyed, resized, or reparented.

The option reuses the existing tab peer, tab drawing stages, enabled state and
selection signals. Programmatic selection remains silent. Painted selectors
reveal the selected label after selection and resize. `get_tab_extent()` reports
the configured band including the selected-tab join, so a toolbar can host the
control without an application height constant. `on_native_activation()` validates
an enabled item before emitting `on_activate`; double-clicking a selection-only
tab can invoke a consumer action such as renaming a sheet. Ordinary tab behavior
is unchanged. Keep the legacy `tab_strip` API for compatibility; new selectors
should use this mode instead of duplicating its tab painter.

### Configuration shared with non-UI consumers

`configuration_options` MAY specify an explicit application identity and user,
system, or read-only defaults scope. System scope MUST NOT consult per-user
stores or user-selected XDG paths. OS adapters own the machine location and
format; the optional shipped text defaults layer is parsed by the common core.
A missing key may fall back; malformed data and storage failures MUST propagate.
The standalone `native_configuration` component MUST use these same sources
without linking a window toolkit. Full Native retains the existing implicit
`app::get_name()` user-preference constructor.
