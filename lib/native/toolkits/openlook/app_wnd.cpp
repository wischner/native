//
// Implements XView application, modeless, and modal windows around a
// native Frame and Panel drawing/control surface.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <stdexcept>

#include <native.h>
#include <native/app.h>
#include <native/app_wnd.h>
#include <native/file_dialog.h>
#include <native/modal_wnd.h>

#include <X11/Xlib.h>
#include <xview/canvas.h>
#include <xview/font.h>
#include <xview/icon.h>
#include <xview/notify.h>
#include <xview/rectlist.h>
#include <xview/svrimage.h>
#include <xview/win_input.h>
#include <xview/window.h>
#include <xview/xview.h>
#include <xview_private/icon_impl.h>

#include "globals.h"
#include "panel_painting.h"
#include "../../mouse_state.h"
#include "../../window_icon.h"
#include "../x_keyboard.h"
#include "../x_window_icon.h"
#include "../x_window_title.h"
#include "window_position.h"
#include "xview_init.h"

extern "C" void rl_initwithrect(Rect *, Rectlist *);
extern "C" void rl_free(Rectlist *);

namespace
{
    // Application icon objects. XView frames destroy only their own
    // default icon, so Native destroys these after the frame.
    struct frame_icon
    {
        Icon icon = XV_NULL;
        Server_image image = XV_NULL;
        Server_image mask = XV_NULL;
        // Whether the image leaves room for XView's label strip.
        bool labelled = false;
    };

    //
    // Free an XView icon's label before the icon is destroyed.
    //
    // Parameters:
    //      icon        - Live icon object, or XV_NULL.
    //
    // Notes:
    //      XView's icon destructor never frees ic_text, and setting a
    //      null XV_LABEL frees it without clearing the pointer before a
    //      repaint reads it. A null ic_text paints no label, so the icon
    //      stays safe until its destruction.
    //
    void release_icon_label(Icon icon) {
        if (!icon)
            return;
        auto *info = ICON_PRIVATE(icon);
        std::free(info->ic_text);
        info->ic_text = nullptr;
    }

    // Destroy icon objects once no frame refers to them.
    void destroy_frame_icon(const frame_icon &value) {
        release_icon_label(value.icon);
        if (value.icon)
            xv_destroy(value.icon);
        if (value.image)
            xv_destroy(value.image);
        if (value.mask)
            xv_destroy(value.mask);
    }

    // Adopt a pixmap; the server image frees it when destroyed.
    Server_image adopt_pixmap(Pixmap pixmap) {
        return pixmap ? static_cast<Server_image>(xv_create(
                            XV_NULL, SERVER_IMAGE,
                            SERVER_IMAGE_PIXMAP, pixmap, nullptr))
                      : XV_NULL;
    }

    //
    // Fit an icon image above XView's label strip.
    //
    // Parameters:
    //      source      - Application icon of any positive size.
    //      edge        - Square icon window edge in pixels.
    //      label       - Height of the bottom strip XView labels.
    //
    // Returns:
    //      An edge-by-edge transparent image with the source fitted
    //      into the square above the strip, centered horizontally.
    //
    std::unique_ptr<native::img> compose_frame_icon(
        const native::img &source, native::dim edge, native::dim label) {
        const auto area = static_cast<native::dim>(
            std::max(1, int(edge) - int(label)));
        const auto fitted = native::detail::fit_window_icon(source, area);
        auto result = std::make_unique<native::img>(edge, edge);
        const int left = (edge - area) / 2;
        for (int y = 0; y < area; ++y)
            std::copy_n(fitted->pixels() + std::size_t(y) * area, area,
                        result->pixels() + std::size_t(y) * edge + left);
        return result;
    }

    // Build an XView icon window drawing a masked image. A labelled
    // icon reserves XView's one-line strip: the font's line height plus
    // the three pixels icon_draw_label clears above it.
    frame_icon create_frame_icon(Frame frame, const native::img &icon,
                                 bool labelled) {
        Display *display = linux::openlook::cached_display;
        const int screen = DefaultScreen(display);
        const native::dim edge =
            native::detail::x_icon_edge(display, screen, 64);
        native::dim label = 0;
        if (labelled)
            label = static_cast<native::dim>(3 + xv_get(
                xv_get(frame, WIN_FONT), FONT_DEFAULT_CHAR_HEIGHT));
        const auto composed = compose_frame_icon(icon, edge, label);
        auto pixmaps = native::detail::create_x_icon_pixmaps(
            display, screen, *composed, edge);
        frame_icon result;
        result.labelled = labelled;
        result.image = adopt_pixmap(pixmaps.image);
        if (!result.image)
            native::detail::free_x_icon_pixmaps(display, pixmaps);
        else {
            pixmaps.image = None;
            result.mask = adopt_pixmap(pixmaps.mask);
            if (!result.mask)
                native::detail::free_x_icon_pixmaps(display, pixmaps);
        }
        if (result.image && result.mask)
            result.icon = static_cast<Icon>(xv_create(
                xv_get(frame, XV_ROOT), ICON,
                XV_OWNER, frame,
                ICON_IMAGE, result.image,
                ICON_MASK_IMAGE, result.mask,
                ICON_TRANSPARENT, TRUE,
                XV_WIDTH, edge,
                XV_HEIGHT, edge,
                nullptr));
        if (!result.icon) {
            destroy_frame_icon(result);
            throw std::runtime_error(
                "OpenLook/XView: failed to create a frame icon.");
        }
        return result;
    }

    native::mouse_button decode_button(int action) {
        switch (action) {
        case ACTION_SELECT:
            return native::mouse_button::left;
        case ACTION_ADJUST:
            return native::mouse_button::middle;
        case ACTION_MENU:
            return native::mouse_button::right;
        default:
            return native::mouse_button::none;
        }
    }

    void ensure_backbuffer(native::app_wnd *owner,
                           int width,
                           int height) {
        if (!owner || !linux::openlook::cached_display ||
            width <= 0 || height <= 0)
            return;
        auto *cache = linux::openlook::wnd_gpx_bindings
                          .object_from_handle(owner);
        if (!cache ||
            (cache->backbuffer &&
             cache->buffer_width == width &&
             cache->buffer_height == height)) {
            return;
        }

        if (cache->backbuffer) {
            XFreePixmap(
                linux::openlook::cached_display,
                cache->backbuffer);
        }
        const Window drawable = linux::openlook::drawable(owner);
        if (drawable == None)
            return;
        cache->backbuffer = XCreatePixmap(
            linux::openlook::cached_display,
            drawable,
            static_cast<unsigned int>(width),
            static_cast<unsigned int>(height),
            DefaultDepth(
                linux::openlook::cached_display,
                DefaultScreen(linux::openlook::cached_display)));
        cache->buffer_width = width;
        cache->buffer_height = height;
    }

    void paint_panel(Panel panel,
                     Xv_Window paint_window,
                     Rectlist *areas,
                     bool preserve_items) {
        auto *owner = dynamic_cast<native::app_wnd *>(
            linux::openlook::wnd_bindings.object_from_handle(panel));
        if (!owner || !owner->get_created())
            return;

        const Window window = paint_window
                                  ? static_cast<Window>(xv_get(
                                        paint_window, XV_XID))
                                  : None;
        if (window == None)
            return;

        const int width = static_cast<int>(xv_get(panel, XV_WIDTH));
        const int height = static_cast<int>(xv_get(panel, XV_HEIGHT));
        native::rect invalid(0, 0, width, height);
        if (areas && !rl_empty(areas)) {
            invalid = native::rect(
                areas->rl_bound.r_left + areas->rl_x,
                areas->rl_bound.r_top + areas->rl_y,
                areas->rl_bound.r_width,
                areas->rl_bound.r_height);
        }

        native::gpx &graphics = owner->get_gpx();
        ensure_backbuffer(owner, width, height);
        // OLGX has its own GCs. Rebuild the complete off-screen scene
        // so a partial exposure cannot select a different theme path;
        // only the exposed rectangle is copied to the live Panel.
        const native::rect scene(0, 0, width, height);
        graphics.set_clip(scene);
        graphics.clear(graphics.get_paper());
        native::wnd_paint_event event(scene, graphics);
        const native::detail::window_guard paint_guard(*owner);
        owner->on_native_paint(event);
        if (!paint_guard.alive()) return;

        auto *cache = linux::openlook::wnd_gpx_bindings
                          .object_from_handle(owner);
        if (!cache || !cache->gc || !cache->backbuffer)
            return;
        linux::openlook::copy_panel_background(
            panel, window, *cache, invalid, preserve_items);
        if (!preserve_items)
            native::app::post([panel, invalid] {
                if (!linux::openlook::wnd_bindings.object_from_handle(
                        panel))
                    return;
                for (auto item = static_cast<Panel_item>(
                         xv_get(panel, PANEL_FIRST_ITEM));
                     item;
                     item = static_cast<Panel_item>(
                         xv_get(item, PANEL_NEXT_ITEM))) {
                    auto *child = linux::openlook::wnd_bindings
                                      .object_from_handle(item);
                    if (!child || !child->get_created() ||
                        !child->get_visible())
                        continue;
                    const auto *bounds =
                        reinterpret_cast<Rect *>(xv_get(item, XV_RECT));
                    if (bounds && native::rect(bounds->r_left,
                                               bounds->r_top,
                                               bounds->r_width,
                                               bounds->r_height)
                                      .intersect(invalid)
                                      .w())
                        panel_paint(item, PANEL_NO_CLEAR);
                }
            });
    }

    void repaint_panel(Panel panel,
                       Xv_Window paint_window,
                       Rectlist *areas) {
        paint_panel(panel, paint_window, areas, false);
    }

    void resize_panel(Canvas canvas, int width, int height) {
        auto *owner = dynamic_cast<native::app_wnd *>(
            linux::openlook::wnd_bindings.object_from_handle(canvas));
        if (!owner || width <= 0 || height <= 0)
            return;
        ensure_backbuffer(owner, width, height);
        const native::size dimensions(
            static_cast<native::dim>(width),
            static_cast<native::dim>(height));
        owner->on_native_resize(dimensions);
    }

    // Bring the portable size and the content panel back in line
    // with the frame.
    //
    // CANVAS_RESIZE_PROC is a Canvas attribute and the content is a
    // Panel, so the resize proc set on it never runs and a resized
    // window would otherwise never reach the portable layer: an
    // installed layout would arrange its children once and never
    // again. ConfigureNotify on the frame is the notification that
    // does arrive, so the size is taken from the frame itself.
    void sync_frame_size(native::app_wnd *owner) {
        auto *state = linux::openlook::window_state(owner);
        if (!state || !state->frame || !state->content)
            return;

        const int frame_width =
            static_cast<int>(xv_get(state->frame, XV_WIDTH));
        const int frame_height =
            static_cast<int>(xv_get(state->frame, XV_HEIGHT));
        const int width = frame_width;
        const int height = frame_height - state->menu_height;
        if (width <= 0 || height <= 0)
            return;

        const native::size dimensions(
            static_cast<native::dim>(width),
            static_cast<native::dim>(height));
        if (dimensions.w == owner->get_dimensions().w &&
            dimensions.h == owner->get_dimensions().h)
            return;

        xv_set(state->content,
               XV_WIDTH,
               width,
               XV_HEIGHT,
               height,
               nullptr);

        // Resizing the panel gives it a fresh paint window. Holding
        // the old one would leave every later repaint drawing into a
        // window that is no longer on screen.
        if (Xv_Window paint = static_cast<Xv_Window>(
                xv_get(state->content, CANVAS_NTH_PAINT_WINDOW, 0)))
            state->paint_window = paint;

        ensure_backbuffer(owner, width, height);
        owner->on_native_resize(dimensions);

        // The server clears the window when it changes size and the
        // panel does not redraw its items by itself, so without this
        // controls vanish until something else asks for a repaint.
        // Done after the layout has run, so items are drawn where the
        // new size puts them.
        owner->invalidate();
    }

    Notify_value handle_window_event(
        Xv_Window window,
        Event *event,
        Notify_arg argument,
        Notify_event_type type) {
        auto *owner = reinterpret_cast<native::app_wnd *>(
            xv_get(window, WIN_CLIENT_DATA));
        if (!owner || !event) {
            return notify_next_event_func(
                window,
                reinterpret_cast<Notify_event>(event),
                argument,
                type);
        }

        linux::openlook::permit_input(owner);

        if (auto *state = linux::openlook::window_state(owner);
            state && window == state->frame && state->focus_first_on_map &&
            event_xevent(event) && event_xevent(event)->type == MapNotify) {
            state->focus_first_on_map = false;
            const native::detail::window_guard guard(*owner);
            // The WM must finish mapping before XView can focus a Panel
            // item. Use the same eligible ordering as ordinary Tab traversal.
            native::app::post([owner, guard] {
                if (guard.alive() && owner->get_visible() &&
                    owner->get_input_enabled())
                    owner->on_native_tab({native::key_code::tab,
                        native::key_action::press, false,
                        native::key_modifiers::none});
            });
        }

        native::wnd *receiver = owner;
        if (auto *state = linux::openlook::window_bindings.object_from_handle(owner);
            state && window == state->paint_window) {
            auto item = static_cast<Panel_item>(xv_get(state->content, PANEL_CARET_ITEM));
            if (auto *control = linux::openlook::panel_item_owner(item))
                receiver = control;
        }
        if (XEvent *raw = event_xevent(event);
            raw && native::detail::dispatch_x_tab(*receiver, *raw))
            return NOTIFY_DONE;
        if (XEvent *raw = event_xevent(event);
            raw && native::detail::dispatch_x_keyboard(*receiver, *raw))
            return NOTIFY_DONE;
        const int action = event_action(event);
        if (action == LOC_WINEXIT)
            native::detail::pointer_leave(*owner, native::point(event_x(event), event_y(event)));
        else if (action == LOC_WINENTER)
            native::detail::pointer_hover(owner, native::point(event_x(event), event_y(event)));
        // The window manager's Quit sends WM_DELETE_WINDOW, which
        // XView turns into ACTION_DISMISS for an owned frame (a
        // root-owned one it destroys itself). ACTION_DISMISS is what
        // frame_event_proc() would turn into a FRAME_DONE_PROC call,
        // but installing an event procedure on the frame displaces
        // that procedure, so the done proc never runs: the frame is
        // dismissed while the window still believes it exists, and
        // every later show() re-shows a frame that is gone. Close it
        // here instead. destroy() is idempotent, so a backend path
        // that does reach frame_done() still costs nothing.
        // ACTION_CLOSE is not a close request: OPEN LOOK "Close" means
        // iconify, and XView derives it from the frame's UnmapNotify.
        // It continues to XView, which records the iconic state.
        if (action == ACTION_DISMISS) {
            if (!linux::openlook::permit_input(owner))
                return NOTIFY_DONE;

            owner->request_close();

            // The frame and its panel items are gone. Passing the
            // event on would hand the next procedure in the chain a
            // window that no longer exists, which XView reports as an
            // invalid object, so the dispatch stops here.
            return NOTIFY_DONE;
        }
        if (owner->get_input_enabled()) {
            if (action == LOC_MOVE || action == LOC_DRAG) {
                const native::point local(
                    event_x(event), event_y(event));
                XEvent *motion = event_xevent(event);
                if (motion && motion->type == MotionNotify) {
                    owner->on_native_mouse_move(
                        local,
                        native::point(motion->xmotion.x_root,
                                      motion->xmotion.y_root));
                } else {
                    owner->on_native_mouse_move(local);
                }
            } else if (action == ACTION_SCROLL_UP ||
                       action == ACTION_SCROLL_DOWN) {
                owner->on_native_mouse_wheel(
                    native::mouse_wheel_event(
                        native::point(
                            event_x(event), event_y(event)),
                        action == ACTION_SCROLL_UP ? 1 : -1,
                        native::wheel_direction::vertical));
            } else {
                const native::mouse_button button =
                    decode_button(action);
                if (button != native::mouse_button::none) {
                    owner->on_native_mouse_click(native::mouse_event(
                        button,
                        event_is_down(event)
                            ? native::mouse_action::press
                            : native::mouse_action::release,
                        native::point(
                            event_x(event), event_y(event))));
                }
            }
        }

        XEvent *native_event = event_xevent(event);
        if (native_event && native_event->type == ConfigureNotify) {
            auto *state = linux::openlook::window_state(owner);
            const native::point position =
                linux::openlook::frame_position(
                    state ? state->frame : XV_NULL);
            owner->on_native_move(position);
            sync_frame_size(owner);
        }
        return notify_next_event_func(
            window,
            reinterpret_cast<Notify_event>(event),
            argument,
            type);
    }

    // XView may process a root WM_DELETE_WINDOW through its destroy notifier
    // instead of the frame event procedure. Veto that unconditional teardown;
    // accepted requests later destroy the unbound native frame explicitly.
    Notify_value check_frame_close(Notify_client client, Destroy_status status) {
        auto frame = reinterpret_cast<Frame>(client);
        auto *owner = linux::openlook::frame_bindings.object_from_handle(frame);
        if (status == DESTROY_CHECKING && owner) {
            notify_veto_destroy(client);
            owner->request_close();
            return NOTIFY_DONE;
        }
        return notify_next_destroy_func(client, status);
    }

    void frame_done(Frame frame) {
        native::app_wnd *owner =
            linux::openlook::frame_bindings.object_from_handle(frame);
        if (linux::openlook::permit_input(owner))
            owner->request_close();
    }

    int frame_height(const native::app_wnd *window,
                     const linux::openlook::openlook_window *state) {
        return static_cast<int>(window->get_dimensions().h) +
               (state ? state->menu_height : 0);
    }
} // namespace

namespace linux::openlook
{
    void repaint_window(native::app_wnd *window,
                        const native::rect &area) {
        openlook_window *state = window_state(window);
        if (!state || !state->content || !state->paint_window ||
            area.d.w <= 0 || area.d.h <= 0) {
            return;
        }

        merge_damage(state->pending_damage, area);
        if (state->repaint_pending)
            return;
        state->repaint_pending = true;
        const Panel panel = state->content;
        native::app::post([panel] {
            auto *owner = dynamic_cast<native::app_wnd *>(
                wnd_bindings.object_from_handle(panel));
            auto *current = owner ? window_state(owner) : nullptr;
            if (!current)
                return;
            current->repaint_pending = false;
            const auto damage = current->pending_damage;
            current->pending_damage = {};
            Rect rectangle{damage.x1(),
                           damage.y1(),
                           static_cast<short>(damage.w()),
                           static_cast<short>(damage.h())};
            Rectlist areas{};
            rl_initwithrect(&rectangle, &areas);
            paint_panel(panel, current->paint_window, &areas, true);
            rl_free(&areas);
            XFlush(cached_display);
        });
    }
} // namespace linux::openlook

namespace native
{
    void app_wnd::apply_title() {
        auto *state = linux::openlook::window_state(this);
        if (!state || !state->frame) {
            throw std::runtime_error(
                "OpenLook/XView: missing frame binding.");
        }
        xv_set(state->frame,
               FRAME_LABEL,
               _title.c_str(),
               nullptr);
        detail::set_x_window_title(linux::openlook::cached_display,
            static_cast<Window>(xv_get(state->frame, XV_XID)), _title);
    }

    void app_wnd::apply_icon_text() {
        auto *state = linux::openlook::window_state(this);
        if (!state || !state->frame) {
            throw std::runtime_error(
                "OpenLook/XView: missing frame binding.");
        }
        const std::string &text = get_effective_icon_text();
        // A custom image is fitted above the label strip only while a
        // label exists, so recompose it when that changes.
        auto *current = detail::peer_state<frame_icon>(*this);
        if (_icon && current && current->labelled == text.empty()) {
            apply_icon();
            return;
        }
        // XView clients paint their own icon label, so olwm draws none.
        // The label also covers XView's default icon. XV_LABEL with null
        // keeps a freed pointer, so empty text is passed instead.
        if (auto icon = static_cast<Icon>(
                xv_get(state->frame, FRAME_ICON)))
            xv_set(icon, XV_LABEL, text.c_str(), nullptr);
        // XView stores WM_ICON_NAME as STRING; publish UTF-8 forms.
        detail::set_x_icon_name(linux::openlook::cached_display,
            static_cast<Window>(xv_get(state->frame, XV_XID)), text);
    }

    void app_wnd::apply_icon() {
        auto *state = linux::openlook::window_state(this);
        if (!state || !state->frame) {
            throw std::runtime_error(
                "OpenLook/XView: missing frame binding.");
        }
        auto *current = detail::peer_state<frame_icon>(*this);
        if (!current) {
            current = new frame_icon;
            detail::assign_peer_state(*this, current);
        }
        const frame_icon previous = *current;
        *current = _icon ? create_frame_icon(
                               state->frame, *_icon,
                               !get_effective_icon_text().empty())
                         : frame_icon{};
        // A null icon makes XView restore the frame's default icon.
        // Replacing the default icon destroys it, so free its label.
        if (current->icon || previous.icon) {
            release_icon_label(static_cast<Icon>(
                xv_get(state->frame, FRAME_ICON)));
            xv_set(state->frame, FRAME_ICON, current->icon, nullptr);
        }
        destroy_frame_icon(previous);
        detail::set_x_net_wm_icon(linux::openlook::cached_display,
            static_cast<Window>(xv_get(state->frame, XV_XID)),
            _icon.get());
        // A replaced or default icon starts without the label.
        apply_icon_text();
    }

    void app_wnd::create_native() {
        validate_owner_created();
        linux::openlook::initialize_xview();

        auto *self = this;
        Frame native_owner = XV_NULL;
        if (app_wnd *owner = get_owner()) {
            auto *owner_state = linux::openlook::window_state(owner);
            native_owner = owner_state ? owner_state->frame : XV_NULL;
        }
        Frame frame = static_cast<Frame>(xv_create(
            native_owner ? native_owner : XV_NULL,
            FRAME,
            FRAME_LABEL,
            _title.c_str(),
            FRAME_SHOW_LABEL,
            get_native_title_visible() ? TRUE : FALSE,
            XV_X,
            _bounds.p.x,
            XV_Y,
            _bounds.p.y,
            XV_WIDTH,
            _bounds.d.w,
            XV_HEIGHT,
            _bounds.d.h,
            FRAME_DONE_PROC,
            frame_done,
            nullptr));
        if (!frame) {
            throw std::runtime_error(
                "OpenLook/XView: failed to create a frame.");
        }
        if (native_owner) {
            const Window dialog = static_cast<Window>(xv_get(
                frame, XV_XID));
            const Window parent = static_cast<Window>(xv_get(
                native_owner, XV_XID));
            if (dialog != None && parent != None) {
                XSetTransientForHint(
                    linux::openlook::cached_display,
                    dialog,
                    parent);
            }
        }

        auto *state = new linux::openlook::openlook_window;
        state->frame = frame;
        try {
            linux::openlook::window_bindings.register_pair(
                self, state);
            linux::openlook::frame_bindings.register_pair(frame, self);
        notify_interpose_destroy_func(frame,
            reinterpret_cast<Notify_func>(check_frame_close));
            self->menu.attach(*self);

            Panel menu_bar = XV_NULL;
            if (self->menu.id()) {
                auto *menu_state = linux::openlook::menu_bindings
                                       .object_from_handle(
                                           self->menu.id());
                menu_bar = menu_state ? menu_state->bar : XV_NULL;
                state->menu_height = menu_bar
                                         ? static_cast<int>(xv_get(
                                               menu_bar, XV_HEIGHT))
                                         : 0;
            }

            state->content = static_cast<Panel>(xv_create(
                frame,
                PANEL,
                PANEL_LAYOUT,
                PANEL_HORIZONTAL,
                PANEL_BORDER,
                FALSE,
                PANEL_REPAINT_PROC,
                repaint_panel,
                CANVAS_RESIZE_PROC,
                resize_panel,
                XV_Y,
                state->menu_height,
                XV_WIDTH,
                _bounds.d.w,
                XV_HEIGHT,
                _bounds.d.h,
                nullptr));
            if (!state->content) {
                throw std::runtime_error(
                    "OpenLook/XView: failed to create content panel.");
            }
            state->paint_window = static_cast<Xv_Window>(xv_get(
                state->content, CANVAS_NTH_PAINT_WINDOW, 0));
            if (!state->paint_window) {
                throw std::runtime_error(
                    "OpenLook/XView: panel has no paint window.");
            }
            xv_set(state->paint_window,
                   WIN_CLIENT_DATA,
                   self,
                   WIN_NOTIFY_SAFE_EVENT_PROC,
                   handle_window_event,
                   WIN_CONSUME_EVENTS,
                   WIN_ASCII_EVENTS,
                   WIN_UP_ASCII_EVENTS,
                   WIN_LEFT_KEYS,
                   WIN_RIGHT_KEYS,
                   WIN_TOP_KEYS,
                   KBD_USE,
                   KBD_DONE,
                   LOC_WINENTER,
               LOC_WINEXIT,
               LOC_MOVE,
                   LOC_DRAG,
                   WIN_MOUSE_BUTTONS,
                   ACTION_SELECT,
                   ACTION_ADJUST,
                   ACTION_MENU,
                   ACTION_SCROLL_UP,
                   ACTION_SCROLL_DOWN,
                   nullptr,
                   nullptr);
            xv_set(frame,
                   WIN_CLIENT_DATA,
                   self,
                   WIN_NOTIFY_SAFE_EVENT_PROC,
                   handle_window_event,
                   WIN_CONSUME_EVENTS,
                   KBD_USE,
                   WIN_STRUCTURE_NOTIFY,
                   ACTION_SELECT,
                   ACTION_ADJUST,
                   ACTION_MENU,
                   ACTION_CLOSE,
                   ACTION_DISMISS,
                   nullptr,
                   XV_HEIGHT,
                   frame_height(this, state),
                   nullptr);
            linux::openlook::wnd_bindings.register_pair(
                state->content, self);
        } catch (...) {
            linux::openlook::wnd_bindings.unregister_by_object(self);
            linux::openlook::frame_bindings.unregister_by_object(self);
            linux::openlook::window_bindings.unregister_by_handle(self);
            xv_destroy_safe(frame);
            delete state;
            throw;
        }

        if (self == app::main_wnd())
            linux::openlook::main_frame = frame;
        if (_icon)
            apply_icon();
    }

    void app_wnd::show_native() {
        if (!_created) {
            throw std::runtime_error(
                "OpenLook/XView: window is not created.");
        }
        auto *self = this;
        auto *state = linux::openlook::window_state(self);
        if (!state || !state->frame) {
            throw std::runtime_error(
                "OpenLook/XView: missing frame binding.");
        }

        if (get_owner() && !get_visible())
            state->focus_first_on_map = true;

        const point position =
            linux::openlook::constrain_frame_position(
                state->frame, _bounds.p, _bounds.d);
        xv_set(state->frame,
               XV_X,
               position.x,
               XV_Y,
               position.y,
               XV_SHOW,
               TRUE,
               WIN_FRONT,
               nullptr);
        apply_title();
        apply_icon_text();
        self->on_native_move(position);
        linux::openlook::request_frame_extents(state->frame);

        if (get_modal())
            xv_set(state->frame, WIN_SET_FOCUS, nullptr);
        invalidate();
    }

    void app_wnd::destroy_native() {
        if (!_created)
            return;
        auto *self = this;
        auto *state = linux::openlook::window_state(self);

        // Drop the content panel's binding before anything is torn
        // down. Destroying a child item makes XView clear it, which
        // calls the repaint procedure, which would otherwise repaint
        // a panel whose items are half destroyed. Without the
        // binding the procedure has no owner to find and returns.
        linux::openlook::wnd_bindings.unregister_by_object(self);
        if (state) {
            if (state->paint_window)
                xv_set(state->paint_window, WIN_CLIENT_DATA, nullptr, nullptr);
            if (state->frame) {
                xv_set(state->frame, WIN_CLIENT_DATA, nullptr, nullptr);
                // XView reparents its shared focus arrow into the last
                // active Panel. Detach it before retiring children:
                // panel_destroy otherwise traverses FRAME_NEXT_PANE
                // through a focus target that may already be destroyed.
                const auto indicator = xv_get(state->frame, FRAME_FOCUS_WIN);
                if (indicator)
                    xv_set(indicator, XV_SHOW, FALSE,
                           WIN_PARENT, state->frame, nullptr);
            }
        }

        // XView does not order separately queued safe destruction by
        // dependency. Release portable children first, then destroy the
        // native frame in the next posted turn, after item callbacks and
        // their queued safe cleanup have returned.
        destroy_owned_windows();
        destroy_children();

        linux::openlook::frame_bindings.unregister_by_object(self);
        linux::openlook::window_bindings.unregister_by_handle(self);

        frame_icon icon;
        if (auto *current = detail::peer_state<frame_icon>(*self)) {
            icon = *current;
            *current = {};
        }
        if (state) {
            Frame frame = state->frame;
            state->frame = XV_NULL;
            state->content = XV_NULL;
            state->paint_window = XV_NULL;
            delete state;
            if (frame) {
                // The frame destroys a default icon without its label.
                release_icon_label(static_cast<Icon>(
                    xv_get(frame, FRAME_ICON)));
                app::post([frame, icon] {
                    xv_destroy(frame);
                    destroy_frame_icon(icon);
                });
            }
        } else {
            destroy_frame_icon(icon);
        }
        if (self == app::main_wnd()) {
            linux::openlook::exit_requested = true;
            linux::openlook::main_frame = XV_NULL;
        }
    }
} // namespace native
