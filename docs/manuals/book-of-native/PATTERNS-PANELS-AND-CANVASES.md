# Patterns: Structural Panels and Paintable Canvases

## Document window scrollbars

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
them: one unit is one theme line, and programmatic scrolls move the elevator
silently. Those Scrollbars hand keyboard focus back to the canvas, and resizing
the canvas emits `on_wnd_resize` as on the other X backends. Other backends retain their existing canvas controls and geometry
through the default adapter.

`canvas::get_window_scrollbars()` reports whether the frame owns scrolling.
The axis visibility getters include frame bars; `get_client_bounds()` always
excludes only chrome inside the canvas. Drawers continue using the same
content bounds, scroll position, paint and input API.


This chapter expands Architecture Sections 18 and 19. Native has two concrete
child windows that carry no semantics of their own. A `panel` parents and lays
out other controls. A `canvas` hands its whole client viewport to application
painting and owns the scrollbars around it. They are deliberately separate
abstractions, and neither derives from the other.

A layout's input cell can be taller than a native single-line control.
Entries, combos and date/time pickers resolve to the theme's standard input
height and center inside bounds allocations; their cache reflects that smaller
field. Multiline text edits and ordinary panel/canvas children retain the
requested allocation. Status bars reserve the outermost bottom strip before
bottom toolbars, including when attached to a panel or canvas.

OPEN LOOK represents nested canvas and toolbar surfaces as XView Frame
siblings. Showing a panel or canvas raises visible descendants after their
ancestors, preserving the portable hierarchy's stacking order. A canvas-hosted
toolbar and its controls therefore remain visible when the canvas is shown.

## Why two classes and not one

`wnd` is abstract: it defines hierarchy, geometry, layout, painting, and input,
but every concrete window has to supply `create()`, `show()`, and `destroy()`.
Before these two classes, an application that simply wanted an empty region had
to pick a semantic control that happened to look empty, or subclass `wnd` and
write backend code — which is exactly what the public API exists to avoid.

The two roles do not combine cleanly:

| Responsibility | `panel` | `canvas` |
| --- | --- | --- |
| Concrete child `wnd` | Yes | Yes |
| Primary purpose | Host controls | Draw application content |
| Uses a layout manager | Yes | No |
| Parents ordinary child controls | Yes | No |
| Application owns client painting | No | Yes |
| Receives pointer input for content tools | No | Yes |
| Usable as tab or split content | Yes | Yes |
| May own inherited non-client edges | Yes | Yes |
| Stores application or model data | No | No |

A container that also painted would have to decide whether an exposed region
belongs to a child or to a paint subscriber on every repaint. A drawing surface
that also parented controls would have to reconcile a layout pass with a
scrolled content transform. Keeping them apart means each has one answer.

## The panel is inherited behavior, not new behavior

`panel` adds three constructors, a destructor, one background draw stage, and
the three protected backend hooks. Everything else already existed on `wnd`:

```cpp
native::panel page;
native::button command("Run");
native::canvas drawing;

command.set_parent(&page);
drawing.set_parent(&page);

auto grid = std::make_unique<native::grid_layout_manager>();
(*grid) << native::row(native::pixels(28))
        << native::row(native::star())
        << native::column(native::star())
        << native::cell(command, 0, 0)
        << native::cell(drawing, 1, 0);
page.set_layout(std::move(grid));
```

`set_parent()` registers the child in the panel's inherited `_children` list
and in the active layout. Installing a layout registers the children the panel
already has. Either order registers each child exactly once, and a child
assigned to a panel that already has a layout is placed immediately.

## Child lifecycle is explicit

A panel supplies a native parent. It does not create or show children on their
behalf, because it cannot know whether a registered child should start visible.
The order is:

1. Construct the panel and its children.
2. Assign the panel's parent.
3. Assign each child's parent to the panel.
4. Install the panel layout.
5. Create the panel.
6. Create and show children from `on_wnd_create`, or after panel creation.
7. Show the panel.

Step 6 works because `panel::create()` establishes the backend parent binding
and sets `get_created()` *before* emitting `on_wnd_create`. Every backend does
this in the same order for the same reason: a child resolving its native parent
during that callback has to find one.

Specialized containers — `tab_view`, `accordion`, `split_view` — keep their own
content-creation policies. They know which content is currently shown; a panel
does not.

## Backend hosts

Each backend gives the panel the toolkit's own empty container. Native's base
`draw_background()` stage requests the ordinary control-host surface before
inherited paint subscribers; a derived panel may replace just that stage.
Where the toolkit fills an empty host itself, the request resolves to the same
native resource colors:

| Backend | Host |
| --- | --- |
| GTK Wayland / elementary | GtkOverlay drawing area and clipped, non-measured GtkFixed child host; current child bounds do not increase parent minimums |
| X11/Athena | Private Xaw `Form` subclass; portable layout owns bounds, child preferences cannot resize/unmap the panel |
| OpenMotif | `XmForm` child with `XmRESIZE_NONE` |
| OPEN LOOK/XView | Borderless `PANEL` on the frame at the accumulated child offset |
| Window Maker/WINGs | `WMFrame` with `WRFlat` relief |
| Windows | Child window of a Native class whose brush is `COLOR_BTNFACE` |
| Haiku | Child `BView` with the panel background view color and no `B_WILL_DRAW` |
| macOS | Child `NSView` filling `windowBackgroundColor`, explicitly clipped to its bounds |
| SDL2, GEMix | Nested region of the emulated-control tree, filled with the themed `surface_kind::panel` |

The emulated backends are the interesting case. SDL2 and GEMix have no real
child windows, so every control is painted into one window surface and matched
against it during dispatch. Introducing a container meant those backends had to
stop matching on a control's *immediate* parent and start matching on its
*root* window, accumulating ancestor offsets into the position they paint and
hit-test with. SDL2 panels, tabs, split views, accordions, and canvases share
one pass ordered by parent depth, under everything they contain, so a
container never erases its own descendants. GEMix also paints its panels
and canvases before their descendants.

## The canvas viewport

A canvas has three nested regions:

```
+-- canvas bounds -------------------------------+
| +-- chrome bounds ------------------+ |        |
| | +-- client bounds (viewport) --+  | | scroll |
| | |                              |  | | bar    |
| | |   application painting       |  | |        |
| | +------------------------------+  | |        |
| |   rulers reserve here             | |        |
| +-----------------------------------+ |        |
|            horizontal scrollbar                |
+------------------------------------------------+
```

Scrollbars occupy the outermost edges; non-client strips such as rulers stack
inside them. That ordering is what makes the vertical ruler stop above a
visible horizontal scrollbar rather than run under it.

`wnd` gained one protected hook to express this:

```cpp
// Return the host-relative area left for non-client elements and the
// client after this window's own edge chrome.
virtual rect get_chrome_bounds() const;
```

A plain window returns its complete bounds, so nothing changed for existing
controls. `canvas` returns its bounds minus the visible scrollbar extents.
`get_client_bounds()` is then `reserve_non_client(get_chrome_bounds())`, and
non-client strips are placed inside the same chrome rectangle. One hook keeps
both the client area and the strip geometry consistent.

## Resolving scrollbar visibility

The two axes are not independent: showing a vertical scrollbar narrows the
viewport, which can push the horizontal axis into overflow. The resolution loop
therefore only ever turns visibility *on*, which guarantees it settles:

```cpp
for (int pass = 0; pass < 3; ++pass) {
    const rect chrome = reserve_edges(bounds, vertical_extent, horizontal_extent);
    geometry.viewport = reserve_non_client(chrome);

    const bool horizontal = geometry.horizontal_visible ||
        (policy == scrollbar_policy::automatic &&
         _content.width > geometry.viewport.d.w);
    // ... same for the vertical axis
    if (nothing_changed)
        break;
}
```

A 100×100 canvas with 100×200 of content resolves in three passes: neither
scrollbar, then vertical (height overflows), then horizontal too (the vertical
scrollbar left only 84 pixels of width for 100 pixels of content). The third
pass changes nothing and the loop stops.

## 32-bit content in a 16-bit world

`coord` is `int16_t` and `dim` is `uint16_t`, because they describe on-screen
geometry. A drawing is not on-screen geometry. `canvas_content_bounds` and
`canvas_scroll_position` are therefore signed 32-bit, and a negative origin is
normal — a diagram page can extend left of and above its own origin.

Thirty-two bits is a deliberate middle point. It is far past what `coord` can
express, so a zoomed drawing is never truncated by screen geometry, and it is
still a value every backend, file format, and scripting boundary handles
without a widening conversion.

Overflow is still a real case rather than a theoretical one, because a span of
`UINT32_MAX` added to a negative origin does not fit back into `int32_t`. All
of it is handled by accumulating in a wider type and clamping once:

```cpp
std::int32_t saturating_advance(std::int32_t origin, std::uint32_t delta) {
    const std::int64_t sum = static_cast<std::int64_t>(origin) +
                             static_cast<std::int64_t>(delta);
    return sum > int32_max ? int32_max : static_cast<std::int32_t>(sum);
}
```

That is the whole trick, and it is why the content types are the widest thing
in the control that is still narrower than the accumulator available to it.

Mapping the range onto a pixel track uses floating point. A 32-bit value
converts to `double` exactly, so the only approximation is the pixel track's
own resolution. Both endpoints must still land exactly, so
`position_from_track()` special-cases offset zero and the end of travel rather
than relying on rounding.

## Painting order

`canvas::on_native_paint()` runs three stages against one backend notification:

1. The client viewport, clipped to `get_client_bounds()` intersected with the
   invalid rectangle, emitted as `on_wnd_paint`. The subscriber owns every
   pixel; Native draws nothing under or over it.
2. Non-client strips, through the inherited `wnd::draw_non_client()`.
3. Scrollbar arrow buttons, troughs, thumbs, and the corner filler, through
   `theme::draw_scrollbar_part` and `theme::draw_surface`. The reserved edge is
   split by `detail::make_classic_scrollbar_edges()`, the same helper the
   collection controls use, so every portable scrollbar in the library has the
   parts and proportions of one classic bar.

The Athena host replaces scrollbar parts with actual Xaw `Scrollbar`
children in those same reservations, retaining the portable corner filler.
Its buffered copy clips around native children, so it cannot erase their
border or stippled thumb. Per-window peer state adapts native fractions to
the signed content origin and portable range, including exact endpoints;
no public native handle or second geometry model is introduced.

The clip in stage 1 is what enforces the contract. A subscriber that ignores
the invalid rectangle and paints its whole content still cannot reach a ruler,
a scrollbar, a sibling, or the parent.

Native never translates the drawer by the scroll position. Paint rectangles and
pointer coordinates stay viewport-local, and the application applies its own
content transform — it is the only party that knows its zoom, and a transform
imposed here would have to be undone by every subscriber that has one.

## Scrollbar interaction

The canvas owns its scrollbar input. `on_native_mouse_click()` hit-tests the
tracks first: a press on a thumb starts a drag and records the grab offset, a
press on an arrow button steps one themed line height, a press in the empty
trough pages toward the pointer by the current viewport span, and a release ends
the interaction. None of those reach `on_mouse_click`, because a scrollbar press
is chrome, not a client click.

The thumb is hit-tested before the buttons, because a range too small to move
fills its whole trough; the buttons sit outside that trough, so both stay
reachable either way.

The same boundary decides the pointer shape. `canvas::get_cursor_at()` answers
with `get_cursor()` inside `get_client_bounds()` and with `mouse_cursor::arrow`
everywhere else, so an application that selects a crosshair for its drawing
gets it over the drawing and not over the scrollbars or the rulers it never
paints. A canvas has no rows to count, so its line step is the
theme's `list_item_height` — the same unit an `icon_view` arrow steps by.

When a native child owns the track, Athena handles those events instead:
button 1 scrolls forward, button 3 backward, and button 2 jumps/drags the
thumb. Its callbacks enter `on_native_scroll()` with the absolute content
position. Wheel input over the native track also updates that range.

Everything outside the tracks falls through to the inherited dispatch
unchanged. Wheel input scrolls the matching axis when it can move and still
emits `on_mouse_wheel` exactly once, so a subscriber that wants to zoom on the
wheel still sees every event.

SDL2 preserves the pressed mouse button when translating a canvas gesture.
Its canvas peer retains the active buttons until their matching releases;
motion and releases continue to that canvas even over another control or
outside the root's content area. Capture dispatch precedes menu and collection
hit testing, and a new canvas press is matched to the deepest child before a
containing tab or accordion can consume it. Losing root-window focus releases
the gesture. Destroying a canvas releases its peer and capture state together,
so switching a tab cannot leave a stale captured child pointer behind.

## Interoperability

Both classes are ordinary borrowed child windows, so they work wherever one is
accepted: as `tab_view` content, as either `split_view` pane, as an `accordion`
body, inside another panel, or as a layout-managed child of any host. A panel
is also a valid parent for every existing control, including another panel and
a canvas. That is what lets a tab page hold more than one control:

```
app_wnd
  status_bar                     (bottom non-client)
  split_view
    accordion                    (left pane)
      icon_view                  (one body per category)
    tab_view                     (right pane)
      canvas                     (one per document tab)
        horizontal ruler         (canvas non-client)
        vertical ruler           (canvas non-client)
        horizontal scrollbar     (canvas chrome)
        vertical scrollbar       (canvas chrome)
```

The rulers and scrollbars reserve canvas space only. They never extend across
the stencil pane or the tab strip, because they are attached to the canvas and
resolved against its bounds.

GEMix also orders every structural host in the same painting pass:
parent panels, tab backgrounds, accordions, split views, then descendant
canvases as determined by their ancestry. Canvas chrome consequently
remains visible inside nested tabs. Its AES event loop forwards right
and middle button transitions to the canvas without replacing them with
left clicks.

## Composite inspector hosts

`property_grid` derives from `panel`. Its canvas paints labels and row rules,
while standard editor controls are siblings owned by the panel. This retains
the canvas contract as a paintable surface rather than a general native child
host. Scrolling updates the editors for complete visible rows and preserves
typed model values. Its frame honors `border_sides`; bare panel/canvas classes
still introduce no frame of their own. Toolbar canvases are internal
non-client surfaces, excluded from the host's ordinary layout manager.

The property grid places label, frame, and scrollbar canvases beside native
editors, with no overlapping input surfaces. Its show path restores these
painting regions above the structural Panel on toolkits that flatten native
child hosting. SDL text fields resolve their current root-relative bounds
for painting as well as input.

Custom property dropdowns accept an uncreated panel or canvas from a factory.
The inspector owns that root and hosts it in a titleless popup; child-control
ownership and creation remain the responsibility of the returned container.
Closing or scrolling away the property destroys popup resources before the
source row’s canvas disappears.

Canvas pointer cancellation resets scrollbar pressed/hot state and its drag
offset. SDL focus-loss cleanup clears private canvas capture before dispatching
cancellation instead of fabricating a button release at an outside sentinel
coordinate. Consumers terminate held gestures through `on_mouse_cancel`.

`shader_view` is a canvas-derived drawing leaf with scrollbars initially set to
`never`. It reuses all backend hosts and input routing, composing programmable
CPU image output under the same client clip. Inherited chrome remains available
when an application explicitly enables it. See
[Portable image shaders](PATTERNS-IMAGE-SHADERS.md) for execution and ownership.

On macOS both panel and canvas hosts set `clipsToBounds`. Recent AppKit
versions otherwise allow a dirty region to extend outside the host. A panel
background must remain inside its own frame so it cannot cover sibling
non-client toolbar canvases or their icons.

OPEN LOOK hosts structural Panels directly on the top-level Frame. Both
creation and later geometry changes accumulate all portable ancestor offsets;
a settings page restored after search must not jump to frame-local page
coordinates and cover unrelated controls. Native Panel children still use
their immediate host's local coordinates.

A canvas may opt into window traversal with a positive `set_tab_order()`;
the default zero excludes it. Its `focus()` uses the shared window focus path
and the backend drawing host. Tab/Shift+Tab are consumed for traversal before
physical delivery; other physical keyboard delivery belongs to the focused drawing host. The
[signal chapter](PATTERNS-SIGNALS.md#physical-keys-on-drawing-surfaces) records
the canvas adapters and their press/repeat/release/reset routing. Repeated
identical `set_bounds()` calls do not invalidate a shader canvas’s history.


### GTK wheel units

Wayland and Elementary translate GTK wheel clicks to 24 canvas pixels per
click, matching the SDL and classic X canvas adapters. They preserve the
reported click magnitude. GTK surface-pixel events retain their distance
without that multiplier; fractional pixels accumulate independently on each
axis until representable by the integer wheel event. Zero-distance events
produce no scrolling. This conversion belongs to Native, so applications
use the same canvas behavior across desktops.


### Haiku wheel direction (2026-11-05)

Haiku collection hosts invert BeAPI wheel deltas to Native's up/left-positive
convention, preserving the 24-pixel step for canvases and one-line code-editor
scrolling. Both axes are delivered independently and zero deltas emit no
movement. Top-level window wheel events use the same direction convention.
The public API and control implementation classifications are unchanged.


## Text and chrome acceptance

Canvas composed text respects the preceding physical press's consumed result,
including separately delivered SDL/Windows text messages. Focus/reset clears
that pending state. SDL `canvas::focus()` also restarts native text input after
an editor relinquishes it. Windows decides whether to queue translated text
after dispatching the canvas press. The `vision --new-features` acceptance
window combines typed canvas text with hosted toolbar controls and interactive
ruler markers; see the [walkthrough](../programming-native/22-TOOLBARS-AND-PROPERTIES.md#new-feature-acceptance-window).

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

## Joined toolbar fields and group spacing

Set `tool_item::control_fill_width = true` to let a hosted control occupy its
whole slot width. The default is false, preserving theme control insets.
This removes horizontal gaps between consecutive hosted fields while retaining
their vertical sizing and centering. The toolbar creates each hosted control
before placing it and centers the height the control actually keeps, so a
toolkit minimum such as GTK's entry height stays centered in the slot. Combine it with the control's
`set_border_sides(border_sides::right)` for one dividing line between adjacent
combo boxes; the toolbar continues to supply its own horizontal rules.

Separator items accept a positive `tool_item::length` to set the gap along
the bar. Zero or negative lengths use the theme's `toolbar_separator_length`:
eight pixels on most backends. GEM sets it to zero, which makes the default
gap exactly as long as an icon-only tool on that bar, following its icon
size and thickness.
Toolbar separators use `theme::draw_toolbar_separator`, which delegates to
ordinary separator painting by default. GEM puts the rule at the gap's
trailing edge, so the next tool remains visually square instead of absorbing
half of a centered separator slot. Menu and other separators are unchanged.
