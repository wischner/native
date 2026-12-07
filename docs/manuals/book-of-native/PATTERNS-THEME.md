# Patterns: Custom And Themed Drawing

This chapter expands Section 7 of the architectural standards. Custom drawing
that represents a familiar control should use the public `native::theme`
facade instead of copying the appearance of one operating system.

Rulers have separate `surface_kind::ruler` and `ruler_corner` paper roles.
Their default treatment is header and panel paper respectively; OpenMotif
uses the actual native menu-bar background for both, with menu-foreground
ticks and labels. Table and accordion
headers keep their original colors. Motif table alternate rows blend 10%
of the native data foreground into its background; grid lines blend 65%,
so both remain distinguishable in CDE's dark data palette.

For a table of the available control parts, state fields, and application
examples, see [Drawing Primitives](DRAWING-PRIMITIVES.md#themed-control-primitives).

## GTK 4.14 and elementary native rendering

GTK Wayland and elementary themes use GTK's own renderer instead of inheriting
`emulated_theme`. Complete buttons, checks, radios, lists, menu-bar titles and
editable frames snapshot actual GTK widgets; elementary entries use the same
`GraniteValidatedEntry` factory as live controls. Parsed semantic state selects
native checked/selected, hover, press, insensitive, focus-visible and backdrop
CSS. Labels and indicators therefore retain the widget's native fonts, CSS
padding, gradients, rounded borders, icons and shadows.

Toolbar items draw their labels and images separately. Their empty bezels
use GTK's native background/frame renderer at the supplied dimensions,
including narrow vertical strips, instead of clipping a button widget whose
minimum width is larger. Calls that include a label retain full widget
rendering.

A private `GtkWindow` subclass roots the probes. Its widget map/unmap methods
use the base `GtkWidget` implementation, so children can be snapshotted while
the native desktop surface is never mapped. No visible probe window or popup
is presented. Window graphics cache this root in their opaque peer; image
graphics own a short-lived snapshot root. Each probe is released after its
immutable GTK render node has been built.
Window graphics draw that node directly into the frame-owned Cairo context,
preserving its device scaling, portable offset, active clip and primitive
bounds. Image graphics rasterize the same node to straight-alpha RGBA. Window
themes therefore avoid enlarging a pre-rasterized 1x control on HiDPI targets.
Snapshot coordinates account for GTK's distinction between content origins and
full border/margin bounds. The internal graphics accessor exposes only the
portable offset; Cairo/GSK types remain inside the toolkit.

Partial surfaces, frames, focus outlines, selections and scrollbar troughs or
thumbs use `gtk_snapshot_render_background`, `render_frame` and `render_focus`
with actual native CSS contexts. Menu rows also use `render_layout` and the
native model-button label context. These supported GTK 4.14 entry points are
deprecated since GTK 4.10; their use is isolated behind a scoped compiler
annotation because there is no equivalent public style-context part painter
in this baseline. Actual GTK column-view headers/sort indicators, expander
indicators, grid selections, window close controls and separators provide the
other parts. GTK4 scrollbars have no stepper buttons, so those parts paint
nothing. Pin/unpin captions use native themed icon buttons because GTK has no
standard pinned-window caption control. Rulers/status strips retain portable
layout and compose GTK surface parts rather than simulating a widget skin.

Control metrics are measured from real widgets and their native parts. Respect
the reported minimum sizes: a primitive's supplied bounds remain its clip.
Palette colors are flat semantic samples, not substitutes for a CSS gradient
or a complete control. The explicit state API describes a steady state; it
does not encode a live widget's intermediate CSS animation progress.

## Semantic drawing

macOS button, check and radio primitives draw real `NSButton` controls.
Window drawing temporarily associates a probe outside the destination
window's visible bounds, so AppKit reads the same native window state as
live controls. The probe draws into the caller's clipped context with its
native coordinate orientation and is removed immediately. No visible probe
window is mapped. This preserves native accent colors, fonts and spacing.
Image drawing uses an unmapped host and a premultiplied AppKit bitmap
context, converting its pixels to straight RGBA for composition. It calls
the control renderer directly: AppKit's cached-display path changes active
control appearance and therefore is not the theme reference.

macOS follows the same stock-versus-derived distinction as Windows. Ordinary
buttons/checks/radios call AppKit's renderer. Table and outline rows use native
`NSTableCellView` text and image subviews, and headers use `NSTableHeaderCell`.
`NSCollectionView` items compose `NSImageView`, `NSTextField` and a native
selection box. A stock accordion uses its native disclosure stack without
calling the portable accordion painter. Explicitly derived controls retain
the protected stages; theme primitives remain available for custom visuals.

Motif list primitives use the native list's `XmFontList` and `XmStringDraw`,
not the button font. Content foreground and background are read as a pair
from list resources, preserving CDE's light text on slate data surfaces.
Radio indicators honor `XmNindicatorType` and the display's
`XmNenableToggleVisual`, selecting Motif's own circle or diamond primitive.

Windows stock buttons, checks, radios, trees, icon views and table headers
retain native control painting, metrics and interaction. A Common Controls v6
manifest enables visual styles. Theme samples use matching UxTheme button
parts (with classic GDI fallback) and native list font metrics. Derived control
types retain owner/custom-draw stages for application overrides. Virtual table
group rows retain an adapter because Windows does not support group view
with `LVS_OWNERDATA`.

X11/Athena uses its native flat two-color control resources. Its table
alternate-row color equals the white content surface instead of synthesizing
gray stripes. Collection image drawing thresholds scaled pixels to black or
white, including transparency, so interpolated icons do not introduce color
or gray fringes. This happens only in X11 collection windows: source images,
image graphics and application canvases retain full RGBA color. Accordion
headers draw a top separator; selected tabs use white paper, black labels and
an open page join. Xaw alerts receive locally copied monochrome bitmap assets
through their native icon resource.

The GEMix palette is monochrome. Its custom radio primitive uses the same
circle and selected dot as the live radio; headers retain complete outlines,
status surfaces carry a top separator, and scrollbar parts use flat GEM-style
frames, stippled tracks, and arrow buttons. Scrollbar arrows use the original
outlined symbols with shafts from `AtariSTHigh.fnt` (glyphs 1–4), with the same
font-cell centering and directional offsets as AES window arrows. Pressed
buttons invert the face and glyph; short buttons clip the glyph inside the
frame. The four original bitmap symbols remain available as a built-in
fallback if the font resource cannot be loaded. Offscreen stock text reads the
same immutable GEM bitmap font resource as VDI window text. Unsupported Unicode is
substituted predictably, including a printable three-dot ellipsis, before both
measurement and rendering.

Painted icon grids and trees resolve their scrollbar bounds, arrow buttons,
trough, thumb, range, and line step through `make_collection_scrollbar()`.
The GEM pointer dispatcher uses that same geometry before item hit testing.
Arrow buttons step on press, the trough pages by one viewport, and a thumb
keeps pointer capture until release even outside its window. Every scrollbar
press consumes its release, so scrolling does not select or activate an item.
Destroying the captured collection clears the root peer's capture.
Reapplying unchanged tree metrics during painting preserves the manual scroll
offset. Only changed row height triggers selection visibility adjustment in
that paint path, so a selected first row does not prevent scrolling downward.

The theme API describes what is being drawn rather than how one toolkit draws
it. Its primitives include complete buttons, checks, radios, lists, menu bars
and menu items, popup frames, and list items. Reusable advanced parts cover
surfaces, selections, focus, disclosures, separators, and scrollbars. The
facade also provides compact caption buttons and semantic separators. The
backend decides how each primitive is decomposed for its native painter.

Theme primitives paint only. Live controls, including `accordion` and
`icon_view`, and `tree_view`, remain `wnd` subclasses and use native widgets
when available.

Every public control is inheritable. Its protected virtual painting stages are
the owner-draw contract: simple controls dispatch background, border or
indicator, text/content, and focus stages from their complete control entry
point, while collections also split rows, cells, images, disclosures, and
scrollbars. Windows and panels expose their surface background, and split
views separate the splitter background from its grip. The grip stage delegates
to `theme::draw_splitter_grip()` using the divider's axis. GEM supplies three
centered one-pixel dots; the base theme retains its short line. The default pixels are
drawn inside each base virtual method. A derived implementation can therefore
replace a part, or add to it by calling base:

```cpp
void result_table::draw_cell_content(
    native::gpx &graphics,
    native::theme &appearance,
    native::table_row_id row,
    std::size_t model_row,
    const native::table_column &column,
    const native::table_cell &cell,
    const native::rect &bounds,
    const native::theme::state &state) {
    native::table_view::draw_cell_content(
        graphics, appearance, row, model_row,
        column, cell, bounds, state);
    // Draw an application-specific decoration after native content.
}
```

Renderers invoke these stages directly; they do not draw a default and then
call an owner hook. Native backends enter them through the platform's normal
custom-draw, cell/view, expose, or repaint facility, keeping native input and
metrics while allowing the same derived C++ class on every backend.

A complete themed check or radio and the corresponding live control stages
share one visual contract: the panel background, indicator geometry, stock
control font, semantic colors, and focus treatment must agree. SDL's emulated
controls follow this rule directly so theme samples compare pixel-for-pixel
with ordinary controls.
Haiku supplies its own checkbox drawing stages entirely within its platform
backend. Its indicator and label use `BControlLook` through the Haiku theme,
with separate clips preserving the owner-draw stage boundaries. The default
checkbox renderer used by SDL2 and other backends is not compiled into Haiku;
only the public C++ property/event model is shared.

Interaction is also expressed semantically:

```cpp
native::theme::state state;
state.hot = true;
state.pressed = false;
state.selected = false;
state.disabled = false;
state.focused = true;
state.active = true;
```

Backends interpret the same state using their native theme facilities or a
portable fallback. Application code does not choose native colors, bevel
widths, widget classes, or theme-part identifiers.

## Borrowed graphics context

A theme object is created by the active backend around a borrowed `gpx &`:

```cpp
bool handle_paint(native::wnd_paint_event event) {
    auto painter = native::theme::create(event.g);
    native::theme::state state;
    state.hot = pointer_inside;
    state.pressed = button_down;

    painter->draw_button(
        native::rect(20, 20, 120, 32),
        "Continue",
        state);
    return true;
}
```

The returned object implements the abstract `theme` interface for the active
platform or toolkit and does not own the context. When it is created around a
paint-event context, both are callback-scoped and must not be stored.

## Native rendering first

A backend should use a native theme or toolkit primitive when that primitive
can draw correctly into the target. Examples include Windows theme drawing,
Motif `XmeDraw*` helpers, XView OLGX primitives, WINGs relief and indicator
resources, and the equivalent AppKit or BeAPI facilities.

Native rendering is preferred because it follows the user's current colors,
metrics, accessibility settings, theme version, and interaction conventions.
It should not be approximated in shared code when the platform already exposes
the correct operation.

OPEN LOOK command buttons and toolbar commands use the SDK's
`olgx_draw_button_aligned()` with horizontal and vertical centering. The
SDK adapts ordinary XView Panel buttons to that same renderer; menu rows
and menu-mark buttons keep their native alignment. Replacing a live command
caption reapplies its allocated width.

OPEN LOOK button primitives retain XView's intrinsic text-button height;
allocating a taller layout cell does not stretch a native
text button. Exclusive choices use OLGX's rectangular choice-item primitive,
not an oblong command button or a circular radio from another toolkit.
OPEN LOOK rebuilds its complete off-screen scene for a partial exposure and
copies only the exposed rectangle. This keeps OLGX geometry and colors stable
instead of switching to a different fallback when an exposed rectangle cuts
through a control. Explicit invalidations are coalesced into the next notifier
turn, avoiding painting during construction or repeated layout setters.

## Portable fallback

A suitable native primitive is not always available. It may be unable to draw
into an image, the toolkit may not expose the requested part, or the selected
backend may emulate that control.

In that case, the backend implementation uses portable `gpx` operations. The
fallback remains in that platform or toolkit directory and must:

- Support the same semantic states.
- Remain legible and usable.
- Use backend-derived palette and metrics where available.
- Work for both native-window and image targets when required.
- Avoid embedding one platform's appearance in shared code.

Reporting that native drawing is unavailable does not remove the obligation to
draw the primitive. Every backend must provide a usable result.

## Palette and metrics

GEM supplies a 24-pixel `form_control_height` for standalone single-line
fields, combos and date/time pickers. Default-height (28-pixel) buttons resolve to the same
24-pixel height; explicit non-default button heights remain unchanged.
Property grids, toolbar hosts and settings controls retain
the compact `text_edit_height` throughout their child hierarchy. Other
backends leave the optional form metric at zero and retain their dimensions.

`get_form_control_height()` returns this optional override; zero means use
the ordinary control metrics. It does not change toolbar bands or grid rows.

The facade exposes every backend-selected control dimension through a named
getter. Fixed shapes use getters such as `get_button_height()`,
`get_text_edit_height()` also resolves actual single-line entry, combo and
picker bounds at creation and during geometry updates. Native text-field
metrics drive macOS, Haiku and Win32; GTK uses the largest minimum among its
native entry, dropdown, editable combo and spin controls so every input fits.

`get_text_edit_height()`, `get_tab_height()`, `get_status_bar_height()`, and
`get_disclosure_size()`. Collection geometry includes row, header, tree,
icon-view, border, and padding getters. Linear shapes expose both their fixed
thickness and an orientation-aware size helper:

```cpp
const native::size vertical_scroll = appearance->get_scrollbar_size(
    native::scrollbar_orientation::vertical, available_height);
const native::size bottom_status =
    appearance->get_status_bar_size(available_width);
```

`get_separator_size()`, `get_scrollbar_size()`, and `get_ruler_size()` put the
native extent on the correct axis. Their length argument is supplied by the
layout because a theme cannot determine the available window dimension.

Named color getters cover the complete semantic palette. Buttons and menus
provide normal, disabled, hot, and pressed foreground/background colors plus
their borders, highlights, and shadows. Content, alternating content,
selection, inactive selection, separators, and focus indicators have matching
getters. Every color getter returns an opaque `rgba`; in particular,
`get_content_alternate_background_color()` resolves a backend's optional
alternate-row sentinel into a usable derived color.

The panel color is the normal application-window and container background.
The content color is reserved for editors and item surfaces such as lists,
trees, icon grids, and tables. Painted status parts use panel color with theme
highlight/shadow edges instead of appearing as white editable fields.
Combo arrow buttons use that content color with a compact filled mark. Portable
collection and table scrollbars share one classic composition: matching raised
decrement/increment buttons, a page trough, and a gripped thumb. Disclosure
size remains a backend metric so SDL2 and other compact themes can avoid bulky
hierarchy marks.
Athena tables, icon grids, trees and canvases instead own stock Xaw
`Scrollbar` children. Their stippled thumbs and pointer interaction are
native; the theme suppresses duplicate portable scrollbar parts only in
those window contexts. Standalone theme primitives and image drawing retain
the painted fallback. Menu titles and popups have individual borders without
an additional full-width menu-bar rule.
Haiku icon grids replace fallback scrollbar parts with `BControlLook` drawing
and read the system knob preference. Both table modes instead own actual
`BScrollBar` widgets. Their extent includes the final pixel of Haiku's
inclusive native rectangle. The virtual-table header uses the same native
button-background recipe as `BColumnListView`. Haiku sets
`table_fit_visible_rows` to false so table rows keep their native pitch,
rather than compressing a partially visible page. Its accordion headers omit
the generic blue focus rectangle; the disclosure mark indicates expansion.
Native checkboxes invalidate again after mouse tracking ends, so a repaint
during a change callback cannot leave an unchecked indicator depressed.

The shared table renderer draws a continuous rule beneath column headings.
GEM paints `table_header` surfaces without individual outlines, keeping
the table frame and single vertical column separators. Table group bands
use `theme::draw_table_group_background`; its default delegates to the
ordinary header surface. GEM overrides it to retain the side and bottom
edges while omitting the top edge, including for collapsed groups.
Other header surfaces retain their existing theme appearance.

```cpp
event.g.clear(appearance->get_content_background_color())
       .set_ink(appearance->get_content_foreground_color());
appearance->draw_selection(row, native::selection_shape::row, state);
```

`defaults()` and `native_palette()` remain available for code that needs a
single snapshot. New custom drawing should prefer named getters, which make
the meaning of each value explicit and guarantee opaque color results.

Defaults are only a fallback. A backend should obtain colors, fonts, spacing,
and dimensions from its toolkit whenever possible. Hard-coded values copied
from another platform lead to controls that look wrong and can become unusable
under dark, high-contrast, or enlarged themes.

## Preserve drawing state

A theme primitive borrows a context that its caller may continue using. It
must preserve caller-visible `gpx` state, including:

- Ink and paper colors.
- Pen thickness.
- Selected font.
- Active clipping rectangle.

The implementation should use `gpx::save_state()`, perform the native or
fallback drawing, and let the guard restore state before returning. A caller must not
need backend-specific repair code after drawing a theme primitive.

## Adding a theme primitive

Adding a public primitive changes the cross-platform contract. The work is:

1. Add the semantic operation and any portable state to the abstract interface.
2. Define behavior for every state combination that the operation accepts.
3. Implement native drawing where the backend can support the target.
4. Implement or reuse a portable `gpx` fallback everywhere else.
5. Preserve graphics state in every path, including failures and fallbacks.
6. Update every supported backend and add visual or automated coverage where
   practical.

If the primitive is part of a new public `wnd` subclass, that subclass also
needs the complete lifecycle, event translation, and drawing support described
in [Windows And App Windows](PATTERNS-WINDOWS.md).

## Border masks and menu-themed tools

`border_sides` selects the existing outer edges of controls and non-client
strips. The portable border stage uses the active palette with
`gpx::draw_border(bounds, sides)`. Unselected edges do not suppress internal
row separators, scroll arrows, or check/radio indicators. Tree/accordion
border visibility remains an all/none shorthand.

Toolbar backgrounds and tools reuse `draw_menu_bar()` and
`draw_menu_title()`. Held, selected, and disabled tools use the same semantic menu states and
colors. Momentary tools return to their normal appearance after release. Immutable tool images are drawn in the
configured icon box (16x16 by default; 24x24 and 32x32 are supported) and the
bar grows to accommodate them. Icon and text share a centered content group,
with image alpha preserved over the menu paper. Black monochrome icons adopt
the foreground from `get_toolbar_text_color(state)` in every state;
colored artwork retains its colors. Separately painted labels use that same
query. Its default follows menu colors; GTK resolves normal, hover, pressed,
selected and disabled states from native button CSS, keeping text and button
paper in the same control family.

`draw_toolbar_button(bounds, text, state)` paints a menu-styled command without
a submenu arrow. Its default delegates to menu-title painting; OPEN LOOK
omits the OLGX menu mark while retaining its native button shape and state.

## AppKit toolbar parity

AppKit's `draw_toolbar_button()` uses an actual flexible-height flat `NSButton`,
including its selected, disabled and pressed states. Window and image graphics
follow the same existing native-button path. Live edge bars host those native
controls, so owner-drawn toolbar primitives retain the same flat appearance.
Stock rounded buttons retain AppKit drawing under partial edge masks; clipping
removes requested outer edges. With no selected edges, the native bezel is
disabled entirely so curved corners cannot survive the clipping.

Mac rounded-button edge masks use the intrinsic native control height and
AppKit alignment rectangle rather than trimming the outer view margin.
The same clip applies to native painting and layer composition, so disabling
an edge removes the inset bezel while retaining AppKit's rounded drawing.

AppKit intrinsic sizes describe alignment rectangles. The adapter first uses
`frameForAlignmentRect()` to recover the full native frame, then centers it
inside the requested control bounds. This keeps border removal from clipping
the label by subtracting the native margins twice. The compositor regression
checks every edge-mask combination against actual native bezel and text pixels.

Haiku list primitives use BControlLook's fancy scroll-view frame. Portable list
edge painting clips that same primitive to the requested sides. Accordion
headers share the table-group surface and disclosure without an additional
beveled separator. Toolbar primitives use native Toolbar theme parts on Windows
and flat BControlLook button parts on Haiku. GTK table-header backgrounds
snapshot the frame without its sort-indicator child.

Flexible-toolbar parity checks draw a real native reference control into a
sibling canvas, preserving the primitive's destination context. Directly caching
the button changes its native fill tone and idle text; matching drawing contexts
retains strict state and color comparisons.

Toolbar icons are painted by `theme::draw_toolbar_icon`, which receives their
enabled/selected/disabled state. The common implementation tints binary masks
and preserves color artwork. GEM overrides disabled mask painting with a
black/transparent checkerboard like its disabled stock text, keeping undo/redo
visible without a gray tint that would become white in one-bit image output.

After command painting, `theme::draw_toolbar_border(bounds, edge, sides)`
finishes the strip. Its default does nothing. GEM draws a one-pixel rule on
the content-facing edge: bottom for a top bar, top for a bottom bar, right
for a left bar and left for a right bar. Painting this last keeps full-band
command backgrounds from erasing the rule. The supplied border mask can
disable that edge.

### Toolbar metrics and command icons

Use `get_toolbar_height()` for an application's normal edge band. The theme's
`toolbar_padding` determines command-slot insets, `toolbar_control_padding`
keeps hosted controls inside the band, and `toolbar_separator_length` sets the
default separator gap (zero or less: one icon-only tool). GEM calls `gemctl_chrome_layout` with
the current workstation character and box metrics, uses square full-band
slots, centers controls with one pixel around their borders, and makes
default separators one square slot long. Other
backends retain the default 24-pixel band and two-pixel outer padding.

`native::standard_icon(native::standard_icon_id::file_save)` returns an
immutable shared image or null. GEM provides Ted's exact 16x16 masks for New,
Open, Save, Save As, Undo, Cut, Copy and Paste. Close, Redo, Print and Find have
no stock entry in the audited GEM SDK; callers retain their resource fallback.
Stock lookup works before window creation. See the Ted artwork license in
`lib/native/third_party/ted/COPYING`.

Desktop catalogs supply all twelve commands as 24-pixel straight-RGBA images.
Each request returns artwork for the current appearance; ask again after a
theme change rather than keeping an older image:

| Backend | Source | Notes |
| --- | --- | --- |
| GTK Wayland/elementary | `GtkIconTheme`, freedesktop names such as `document-new` and `edit-copy`, else their `-symbolic` forms | The theme name is resolved once per command; the artwork is rendered through a GTK snapshot and Cairo at each request. Symbolic icons are recoloured with the theme's current foreground, so they stay legible on dark themes. SVG themes need the gdk-pixbuf SVG loader, which the SDK image includes. |
| macOS | SF Symbols such as `doc.badge.plus` and `scissors` | Template symbols are inked with `labelColor` for the application's appearance at each request. |
| Windows | Segoe Fluent Icons, else Segoe MDL2 Assets glyphs used by WinUI command bars | Grayscale coverage is cached per command and inked with the current `COLOR_BTNTEXT` at each request, following high-contrast changes. |

X11, SDL2, Motif, OPEN LOOK, Window Maker and Haiku link
`standard_icon_default.cpp` and return null: their desktops define no command
icon catalog, and installed freedesktop themes are typically SVG-only.

Toolbar extents also respect the minimum image area and the backend's
single-line input height plus both insets. For example, the SDL2 control band
is 28 pixels (24-pixel input plus outer padding), while GEM's 18-pixel fields
fit its 20-pixel band. Explicit larger extents remain supported.
