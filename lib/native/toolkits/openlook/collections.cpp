//
// Implements OPEN LOOK collection and source-editor Panel routing.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <limits>

#include <native.h>

#include <X11/keysym.h>
#include <X11/Xutil.h>
#include <xview/canvas.h>
#include <xview/panel.h>
#include <xview/scrollbar.h>
#include <xview/win_input.h>
#include <xview/xview.h>

#include "collection_host.h"
#include "globals.h"
#include "../x_keyboard.h"
#include "panel_painting.h"
#include "../../table_render.h"
#include "../../table_input.h"
#include "../../mouse_state.h"

namespace
{
    Notify_value handle_scrollbar_event(
        Notify_client client,
        Event *event,
        Scrollbar scrollbar,
        Notify_event_type type);

    Notify_value keep_paint_focus(Notify_client client,
                                  Event *event,
                                  Notify_arg argument,
                                  Notify_event_type type);

    linux::openlook::openlook_collection *state_for(
        native::wnd &owner) {
        return native::detail::peer_state<
            linux::openlook::openlook_collection>(owner);
    }

    void ensure_backbuffer(native::wnd &owner, int width, int height) {
        auto *cache = linux::openlook::wnd_gpx_bindings
                          .object_from_handle(&owner);
        if (!cache || width <= 0 || height <= 0)
            return;
        if (cache->backbuffer && cache->buffer_width == width &&
            cache->buffer_height == height)
            return;
        if (cache->backbuffer)
            XFreePixmap(linux::openlook::cached_display,
                        cache->backbuffer);
        const Window window = linux::openlook::drawable(&owner);
        if (window == None)
            return;
        cache->backbuffer = XCreatePixmap(
            linux::openlook::cached_display,
            window,
            width,
            height,
            DefaultDepth(linux::openlook::cached_display,
                         DefaultScreen(linux::openlook::cached_display)));
        cache->buffer_width = width;
        cache->buffer_height = height;
    }

    int saturated_int(std::size_t value) {
        return value > static_cast<std::size_t>(
                           std::numeric_limits<int>::max())
                   ? std::numeric_limits<int>::max()
                   : static_cast<int>(value);
    }

    void configure_scrollbar(Scrollbar scrollbar,
                             bool visible,
                             int object_length,
                             int page_length,
                             int view_start) {
        if (!scrollbar)
            return;
        const int object = std::max(1, object_length);
        const int page = std::clamp(page_length, 1, object);
        const int start = std::clamp(
            view_start, 0, std::max(0, object - page));
        xv_set(scrollbar,
               SCROLLBAR_OBJECT_LENGTH,
               object,
               SCROLLBAR_PAGE_LENGTH,
               page,
               SCROLLBAR_VIEW_LENGTH,
               page,
               SCROLLBAR_VIEW_START,
               start,
               SCROLLBAR_INACTIVE,
               visible ? FALSE : TRUE,
               XV_SHOW,
               visible ? TRUE : FALSE,
               nullptr);
    }

    void place_scrollbar(Scrollbar scrollbar,
                         int x,
                         int y,
                         int width,
                         int height) {
        if (!scrollbar)
            return;
        xv_set(scrollbar,
               XV_X,
               std::max(0, x),
               XV_Y,
               std::max(0, y),
               XV_WIDTH,
               std::max(1, width),
               XV_HEIGHT,
               std::max(1, height),
               nullptr);
    }

    // Create one hidden, unsplittable XView Scrollbar on a Panel.
    Scrollbar create_scrollbar(Panel panel, bool horizontal) {
        const auto scrollbar = static_cast<Scrollbar>(xv_create(
            panel,
            SCROLLBAR,
            SCROLLBAR_DIRECTION,
            horizontal ? SCROLLBAR_HORIZONTAL : SCROLLBAR_VERTICAL,
            SCROLLBAR_PIXELS_PER_UNIT,
            1,
            SCROLLBAR_SPLITTABLE,
            FALSE,
            XV_SHOW,
            FALSE,
            nullptr));
        if (!scrollbar) {
            throw std::runtime_error(
                horizontal ? "OpenLook/XView: failed to create native "
                             "horizontal scrollbar."
                           : "OpenLook/XView: failed to create native "
                             "vertical scrollbar.");
        }
        // XView installs the Scrollbar handler on both notifier chains.
        for (const auto chain : {NOTIFY_SAFE, NOTIFY_IMMEDIATE}) {
            if (notify_interpose_event_func(
                    scrollbar,
                    reinterpret_cast<Notify_func>(keep_paint_focus),
                    chain) != NOTIFY_OK) {
                xv_destroy_safe(scrollbar);
                throw std::runtime_error("OpenLook/XView: failed to monitor "
                                         "native scrollbar focus.");
            }
        }
        return scrollbar;
    }

    //
    // Keep keyboard focus on the collection a Scrollbar belongs to.
    //
    // Notes:
    //      XView answers a Scrollbar's KBD_USE by parenting the Frame's
    //      focus arrow to the bar's top-left corner, drawing a black
    //      triangle over its anchor. Portable scrollbars never own
    //      focus, and keys must keep reaching the content, so focus
    //      returns to the paint window and the arrow is never shown.
    //
    Notify_value keep_paint_focus(Notify_client client,
                                  Event *event,
                                  Notify_arg argument,
                                  Notify_event_type type) {
        const int action = event ? event_action(event) : 0;
        if (action == KBD_USE || action == KBD_DONE) {
            if (action == KBD_USE) {
                auto *owner = linux::openlook::wnd_bindings
                                  .object_from_handle(static_cast<Panel>(
                                      xv_get(client, XV_OWNER)));
                auto *state = owner ? state_for(*owner) : nullptr;
                if (state && state->paint_window)
                    xv_set(state->paint_window, WIN_SET_FOCUS, nullptr);
            }
            return NOTIFY_DONE;
        }
        return notify_next_event_func(
            client, reinterpret_cast<Notify_event>(event), argument, type);
    }

    // Route a Scrollbar's requests to its owner, interposing once per
    // notify client because a Panel's Scrollbars share one.
    void monitor_scrollbar(linux::openlook::openlook_collection &state,
                           Scrollbar scrollbar) {
        const auto client = static_cast<Notify_client>(
            xv_get(scrollbar, SCROLLBAR_NOTIFY_CLIENT));
        if (!client || client == state.scrollbar_client)
            return;
        if (notify_interpose_event_func(
                client,
                reinterpret_cast<Notify_func>(handle_scrollbar_event),
                NOTIFY_SAFE) != NOTIFY_OK) {
            throw std::runtime_error(
                "OpenLook/XView: failed to monitor native scrollbar.");
        }
        state.scrollbar_client = client;
    }

    //
    // Describe one canvas axis in XView scrollbar units.
    //
    // Notes:
    //      A unit is one theme line, so the OPEN LOOK arrows step a
    //      line as the portable canvas arrows do. The last unit maps
    //      to the exact end of the range, which need not be a whole
    //      number of lines.
    //
    struct canvas_axis
    {
        std::int64_t origin = 0;
        std::int64_t range = 0;
        int line = 1;
        int units = 0;
        int page = 1;
        int start = 0;
    };

    int unit_count(std::int64_t value) {
        // Halved so the object length (units + page) cannot overflow.
        return static_cast<int>(std::clamp<std::int64_t>(
            value, 0, std::numeric_limits<int>::max() / 2));
    }

    canvas_axis canvas_axis_for(native::canvas &content, bool horizontal) {
        const native::canvas_content_bounds bounds =
            content.get_content_bounds();
        const native::rect viewport = content.get_client_bounds();
        const native::canvas_scroll_position scroll =
            content.get_scroll_position();
        canvas_axis axis;
        axis.line = std::max(
            1, native::theme::create(content.get_gpx())
                   ->get_list_item_height());
        axis.origin = horizontal ? bounds.x : bounds.y;
        const std::int64_t extent =
            horizontal ? bounds.width : bounds.height;
        const std::int64_t view =
            horizontal ? viewport.d.w : viewport.d.h;
        axis.range = std::clamp<std::int64_t>(
            extent - view,
            0,
            std::numeric_limits<std::int32_t>::max() - axis.origin);
        axis.units = unit_count((axis.range + axis.line - 1) / axis.line);
        axis.page = std::max(1, unit_count(view / axis.line));
        const std::int64_t offset = std::clamp<std::int64_t>(
            (horizontal ? scroll.x : scroll.y) - axis.origin,
            0,
            axis.range);
        axis.start = offset >= axis.range
                         ? axis.units
                         : unit_count(offset / axis.line);
        return axis;
    }

    std::int32_t canvas_axis_position(const canvas_axis &axis, int start) {
        const std::int64_t offset = std::min<std::int64_t>(
            axis.range,
            static_cast<std::int64_t>(std::max(0, start)) * axis.line);
        return static_cast<std::int32_t>(axis.origin + offset);
    }

    // Create a canvas axis the first time its policy shows it. Without
    // a native Scrollbar the theme keeps painting the portable track.
    void ensure_canvas_scrollbar(
        linux::openlook::openlook_collection &state,
        Scrollbar &slot,
        bool visible,
        bool horizontal) {
        if (slot || !visible || !state.panel)
            return;
        Scrollbar created = XV_NULL;
        try {
            created = create_scrollbar(state.panel, horizontal);
            monitor_scrollbar(state, created);
            slot = created;
        } catch (const std::exception &) {
            if (created)
                xv_destroy_safe(created);
        }
    }

    void configure_canvas_scrollbar(Scrollbar scrollbar,
                                    bool visible,
                                    const canvas_axis &axis) {
        if (!scrollbar)
            return;
        if (!visible) {
            xv_set(scrollbar, XV_SHOW, FALSE, nullptr);
            return;
        }
        if (static_cast<int>(xv_get(scrollbar, SCROLLBAR_PIXELS_PER_UNIT)) !=
            axis.line) {
            xv_set(scrollbar, SCROLLBAR_PIXELS_PER_UNIT, axis.line, nullptr);
        }
        xv_set(scrollbar,
               SCROLLBAR_OBJECT_LENGTH,
               axis.units + axis.page,
               SCROLLBAR_PAGE_LENGTH,
               axis.page,
               SCROLLBAR_VIEW_LENGTH,
               axis.page,
               SCROLLBAR_VIEW_START,
               axis.start,
               SCROLLBAR_INACTIVE,
               axis.units ? FALSE : TRUE,
               XV_SHOW,
               TRUE,
               nullptr);
    }

    void synchronize_scrollbars(
        native::wnd &owner,
        linux::openlook::openlook_collection &state) {
        if (state.synchronizing_scrollbars)
            return;
        state.synchronizing_scrollbars = true;

        const native::size dimensions = owner.get_dimensions();
        const int width = std::max(1, static_cast<int>(dimensions.w));
        const int height = std::max(1, static_cast<int>(dimensions.h));
        const int scrollbar_extent = std::max(
            1, scrollbar_width_for_scale(WIN_SCALE_MEDIUM));

        if (auto *icons = dynamic_cast<native::icon_view *>(&owner)) {
            const int object = std::max(
                1, static_cast<int>(icons->get_content_dimensions().h));
            configure_scrollbar(state.vertical_scrollbar,
                                object > height,
                                object,
                                height,
                                icons->get_scroll_offset());
            place_scrollbar(state.vertical_scrollbar,
                            width - scrollbar_extent,
                            0,
                            scrollbar_extent,
                            height);
        } else if (auto *tree =
                       dynamic_cast<native::tree_view *>(&owner)) {
            const std::size_t count = tree->get_visible_item_count();
            const int row_height = count > 0
                                       ? std::max<int>(
                                             1,
                                             tree->get_row_bounds(0).d.h)
                                       : 1;
            const std::size_t maximum =
                static_cast<std::size_t>(
                    std::numeric_limits<int>::max()) /
                static_cast<std::size_t>(row_height);
            const int object = count > maximum
                                   ? std::numeric_limits<int>::max()
                                   : std::max(
                                         1,
                                         static_cast<int>(count) *
                                             row_height);
            configure_scrollbar(state.vertical_scrollbar,
                                object > height,
                                object,
                                height,
                                tree->get_scroll_offset());
            place_scrollbar(state.vertical_scrollbar,
                            width - scrollbar_extent,
                            0,
                            scrollbar_extent,
                            height);
        } else if (auto *table =
                       dynamic_cast<native::table_view *>(&owner)) {
            auto appearance = native::theme::create(owner.get_gpx());
            const native::theme::metrics metrics =
                appearance->defaults();
            const int header = table->get_header_visible()
                                   ? std::max(0, metrics.header_height)
                                   : 0;
            const int row = std::max(
                1,
                table->get_row_height()
                    ? static_cast<int>(*table->get_row_height())
                    : metrics.table_row_height);
            const int total_rows = std::max(
                1, saturated_int(table->get_display_row_count()));
            int content_width = 0;
            for (const native::table_column &column :
                table->get_columns()) {
                if (column.visible) {
                    const int column_width =
                        static_cast<int>(column.width);
                    content_width =
                        content_width >
                                std::numeric_limits<int>::max() -
                                    column_width
                            ? std::numeric_limits<int>::max()
                            : content_width + column_width;
                }
            }
            content_width = std::max(1, content_width);
            int body_width = width;
            int body_height = std::max(0, height - header);
            const bool needs_vertical =
                static_cast<std::uint64_t>(
                    table->get_display_row_count()) *
                    static_cast<std::uint64_t>(row) >
                static_cast<std::uint64_t>(body_height);
            const bool vertical =
                table->get_vertical_scrollbar_policy() ==
                    native::scrollbar_policy::always ||
                (table->get_vertical_scrollbar_policy() ==
                     native::scrollbar_policy::automatic &&
                 needs_vertical);
            if (vertical) {
                body_width = std::max(
                    0, body_width - scrollbar_extent);
            }
            const bool horizontal =
                table->get_horizontal_scrollbar_policy() ==
                    native::scrollbar_policy::always ||
                (table->get_horizontal_scrollbar_policy() ==
                     native::scrollbar_policy::automatic &&
                 content_width > body_width);
            if (horizontal) {
                body_height = std::max(
                    0, body_height - scrollbar_extent);
            }
            const int page_rows = std::max(1, body_height / row);
            configure_scrollbar(
                state.vertical_scrollbar,
                vertical,
                total_rows,
                page_rows,
                saturated_int(table->get_vertical_scroll_row()));
            configure_scrollbar(
                state.horizontal_scrollbar,
                horizontal,
                content_width,
                std::max(1, body_width),
                table->get_horizontal_scroll_offset());
            place_scrollbar(state.vertical_scrollbar,
                            body_width,
                            header,
                            scrollbar_extent,
                            body_height);
            place_scrollbar(state.horizontal_scrollbar,
                            0,
                            header + body_height,
                            body_width,
                            scrollbar_extent);
        } else if (auto *content =
                       dynamic_cast<native::canvas *>(&owner)) {
            // Match the tracks the portable canvas geometry reserves.
            const bool vertical = content->get_vertical_scrollbar_visible();
            const bool horizontal =
                content->get_horizontal_scrollbar_visible();
            ensure_canvas_scrollbar(
                state, state.vertical_scrollbar, vertical, false);
            ensure_canvas_scrollbar(
                state, state.horizontal_scrollbar, horizontal, true);
            configure_canvas_scrollbar(state.vertical_scrollbar,
                                       vertical,
                                       canvas_axis_for(*content, false));
            configure_canvas_scrollbar(state.horizontal_scrollbar,
                                       horizontal,
                                       canvas_axis_for(*content, true));
            place_scrollbar(state.vertical_scrollbar,
                            width - scrollbar_extent,
                            0,
                            scrollbar_extent,
                            height - (horizontal ? scrollbar_extent : 0));
            place_scrollbar(state.horizontal_scrollbar,
                            0,
                            height - scrollbar_extent,
                            width - (vertical ? scrollbar_extent : 0),
                            scrollbar_extent);
        }

        state.synchronizing_scrollbars = false;
    }

    void paint_and_copy(native::wnd &owner,
                        linux::openlook::openlook_collection &state,
                        const native::rect &requested,
                        bool preserve_items = true) {
        if (!owner.get_created() || !state.panel ||
            !state.paint_window) {
            return;
        }
        synchronize_scrollbars(owner, state);
        const int width = static_cast<int>(xv_get(
            state.panel, XV_WIDTH));
        const int height = static_cast<int>(xv_get(
            state.panel, XV_HEIGHT));
        const native::rect invalid = requested.intersect(
            native::rect(0, 0, width, height));
        if (invalid.d.w <= 0 || invalid.d.h <= 0)
            return;

        auto &graphics = owner.get_gpx();
        ensure_backbuffer(owner, width, height);
        const native::rect scene(0, 0, width, height);
        graphics.set_clip(scene);
        owner.on_native_paint(native::wnd_paint_event(
            scene, graphics));

        auto *cache = linux::openlook::wnd_gpx_bindings
                          .object_from_handle(&owner);
        const Window window = static_cast<Window>(xv_get(
            state.paint_window, XV_XID));
        if (!cache || !cache->gc || !cache->backbuffer ||
            window == None) {
            return;
        }
        linux::openlook::copy_panel_background(
            state.panel, window, *cache, invalid, preserve_items);
        XFlush(linux::openlook::cached_display);
    }

    Notify_value handle_scrollbar_event(
        Notify_client client,
        Event *event,
        Scrollbar scrollbar,
        Notify_event_type type) {
        auto *owner = reinterpret_cast<native::wnd *>(
            linux::openlook::collection_paint_bindings
                .object_from_handle(client));
        auto *state = owner ? state_for(*owner) : nullptr;
        if (owner && state && event &&
            !state->synchronizing_scrollbars &&
            event_id(event) == SCROLLBAR_REQUEST) {
            const int start = static_cast<int>(xv_get(
                scrollbar, SCROLLBAR_VIEW_START));
            auto *content = dynamic_cast<native::canvas *>(owner);
            const bool horizontal =
                scrollbar == state->horizontal_scrollbar;
            if (content &&
                (horizontal || scrollbar == state->vertical_scrollbar)) {
                native::canvas_scroll_position position =
                    content->get_scroll_position();
                (horizontal ? position.x : position.y) =
                    canvas_axis_position(
                        canvas_axis_for(*content, horizontal), start);
                content->on_native_scroll(position);
            } else if (scrollbar == state->vertical_scrollbar) {
                if (auto *icons =
                        dynamic_cast<native::icon_view *>(owner)) {
                    icons->set_scroll_offset(start);
                } else if (auto *tree =
                               dynamic_cast<native::tree_view *>(owner)) {
                    tree->set_scroll_offset(start);
                } else if (auto *table =
                               dynamic_cast<native::table_view *>(owner)) {
                    table->on_native_scroll(
                        static_cast<std::size_t>(std::max(0, start)),
                        table->get_horizontal_scroll_offset());
                }
            } else if (scrollbar == state->horizontal_scrollbar) {
                if (auto *table =
                        dynamic_cast<native::table_view *>(owner)) {
                    table->on_native_scroll(
                        table->get_vertical_scroll_row(),
                        std::max(0, start));
                }
            }
        }
        return notify_next_event_func(
            client,
            reinterpret_cast<Notify_event>(event),
            scrollbar,
            type);
    }

    void repaint(Panel panel,
                 Xv_Window paint_window,
                 Rectlist *areas) {
        auto *owner = linux::openlook::wnd_bindings
                          .object_from_handle(panel);
        if (!owner || !owner->get_created())
            return;
        const int width = static_cast<int>(xv_get(panel, XV_WIDTH));
        const int height = static_cast<int>(xv_get(panel, XV_HEIGHT));
        native::rect invalid(0, 0, width, height);
        if (areas && !rl_empty(areas)) {
            invalid = native::rect(areas->rl_bound.r_left + areas->rl_x,
                                   areas->rl_bound.r_top + areas->rl_y,
                                   areas->rl_bound.r_width,
                                   areas->rl_bound.r_height);
        }
        auto *state = state_for(*owner);
        if (!state)
            return;
        // XView supplies the same paint window held by the collection
        // state. Keep it synchronized in case a Canvas recreates it.
        state->paint_window = paint_window;
        paint_and_copy(*owner, *state, invalid, false);
    }

    void navigate(native::wnd &owner, KeySym symbol, bool extend = false) {
        if (auto *editor =
                dynamic_cast<native::code_edit *>(&owner)) {
            native::code_edit_key key;
            bool handled = true;
            if (symbol == XK_Left)
                key = native::code_edit_key::left;
            else if (symbol == XK_Right)
                key = native::code_edit_key::right;
            else if (symbol == XK_Up)
                key = native::code_edit_key::up;
            else if (symbol == XK_Down)
                key = native::code_edit_key::down;
            else if (symbol == XK_Home)
                key = native::code_edit_key::home;
            else if (symbol == XK_End)
                key = native::code_edit_key::end;
            else if (symbol == XK_Page_Up)
                key = native::code_edit_key::page_up;
            else if (symbol == XK_Page_Down)
                key = native::code_edit_key::page_down;
            else if (symbol == XK_BackSpace)
                key = native::code_edit_key::backspace;
            else if (symbol == XK_Delete)
                key = native::code_edit_key::delete_forward;
            else if (symbol == XK_Return || symbol == XK_KP_Enter)
                key = native::code_edit_key::enter;
            else if (symbol == XK_Tab)
                key = native::code_edit_key::tab;
            else if (symbol == XK_Escape)
                key = native::code_edit_key::escape;
            else
                handled = false;
            if (handled)
                editor->on_native_key(key, extend);
            return;
        }
        if (auto *table =
                dynamic_cast<native::table_view *>(&owner)) {
            if (symbol == XK_Up)
                table->on_native_navigation(
                    native::table_navigation::up, extend);
            else if (symbol == XK_Down)
                table->on_native_navigation(
                    native::table_navigation::down, extend);
            else if (symbol == XK_Home)
                table->on_native_navigation(
                    native::table_navigation::home, extend);
            else if (symbol == XK_End)
                table->on_native_navigation(
                    native::table_navigation::end, extend);
            else if (symbol == XK_Page_Up)
                table->on_native_navigation(
                    native::table_navigation::page_up, extend);
            else if (symbol == XK_Page_Down)
                table->on_native_navigation(
                    native::table_navigation::page_down, extend);
            else if (symbol == XK_Left)
                table->on_native_navigation(
                    native::table_navigation::collapse, extend);
            else if (symbol == XK_Right)
                table->on_native_navigation(
                    native::table_navigation::expand, extend);
            else if (symbol == XK_space)
                table->on_native_navigation(
                    native::table_navigation::toggle, extend);
            else if (symbol == XK_Return || symbol == XK_KP_Enter)
                table->on_native_navigation(
                    native::table_navigation::activate, extend);
            return;
        }
        if (auto *accordion =
                dynamic_cast<native::accordion *>(&owner)) {
            if (symbol == XK_Up)
                accordion->on_native_navigation(
                    native::accordion_navigation::previous);
            else if (symbol == XK_Down)
                accordion->on_native_navigation(
                    native::accordion_navigation::next);
            else if (symbol == XK_Home)
                accordion->on_native_navigation(
                    native::accordion_navigation::first);
            else if (symbol == XK_End)
                accordion->on_native_navigation(
                    native::accordion_navigation::last);
            else if (symbol == XK_Return || symbol == XK_KP_Enter ||
                     symbol == XK_space)
                accordion->on_native_navigation(
                    native::accordion_navigation::toggle);
            return;
        }
        if (auto *tree = dynamic_cast<native::tree_view *>(&owner)) {
            if (symbol == XK_Up)
                tree->on_native_navigation(
                    native::tree_view_navigation::up);
            else if (symbol == XK_Down)
                tree->on_native_navigation(
                    native::tree_view_navigation::down);
            else if (symbol == XK_Left)
                tree->on_native_navigation(
                    native::tree_view_navigation::left);
            else if (symbol == XK_Right)
                tree->on_native_navigation(
                    native::tree_view_navigation::right);
            else if (symbol == XK_Home)
                tree->on_native_navigation(
                    native::tree_view_navigation::home);
            else if (symbol == XK_End)
                tree->on_native_navigation(
                    native::tree_view_navigation::end);
            else if (symbol == XK_Page_Up)
                tree->on_native_navigation(
                    native::tree_view_navigation::page_up);
            else if (symbol == XK_Page_Down)
                tree->on_native_navigation(
                    native::tree_view_navigation::page_down);
            else if (symbol == XK_space)
                tree->on_native_navigation(
                    native::tree_view_navigation::toggle);
            else if (symbol == XK_Return || symbol == XK_KP_Enter)
                tree->on_native_navigation(
                    native::tree_view_navigation::activate);
            return;
        }
        auto *icons = dynamic_cast<native::icon_view *>(&owner);
        if (!icons)
            return;
        if (symbol == XK_Left)
            icons->on_native_navigation(native::icon_view_navigation::left);
        else if (symbol == XK_Right)
            icons->on_native_navigation(native::icon_view_navigation::right);
        else if (symbol == XK_Up)
            icons->on_native_navigation(native::icon_view_navigation::up);
        else if (symbol == XK_Down)
            icons->on_native_navigation(native::icon_view_navigation::down);
        else if (symbol == XK_Home)
            icons->on_native_navigation(native::icon_view_navigation::home);
        else if (symbol == XK_End)
            icons->on_native_navigation(native::icon_view_navigation::end);
        else if (symbol == XK_Page_Up)
            icons->on_native_navigation(
                native::icon_view_navigation::page_up);
        else if (symbol == XK_Page_Down)
            icons->on_native_navigation(
                native::icon_view_navigation::page_down);
        else if (symbol == XK_Return || symbol == XK_KP_Enter)
            icons->on_native_activate(icons->get_selected_index());
    }

    Notify_value handle_event(Xv_Window window,
                              Event *event,
                              Notify_arg argument,
                              Notify_event_type type) {
        auto *owner = reinterpret_cast<native::wnd *>(
            linux::openlook::collection_paint_bindings
                .object_from_handle(window));
        if (!owner || !event)
            return notify_next_event_func(
                window,
                reinterpret_cast<Notify_event>(event),
                argument,
                type);
        XEvent *physical = event_xevent(event);
        // A canvas can host windowless native Panel text items (the
        // property grid does this). Their caret owns keyboard input;
        // canvas composition must not consume it before XView inserts it.
        const auto caret = static_cast<Panel_item>(
            xv_get(window, PANEL_CARET_ITEM));
        auto *editor = caret ? linux::openlook::wnd_bindings
            .object_from_handle(caret) : nullptr;
        if (physical && editor &&
            native::detail::dispatch_x_tab(*editor, *physical))
            return NOTIFY_DONE;
        if (physical &&
            (physical->type == KeyPress || physical->type == KeyRelease) &&
            !editor &&
            native::detail::dispatch_x_keyboard(*owner, *physical))
            return NOTIFY_DONE;
        const int action = event_action(event);
        if (action == LOC_WINEXIT)
            native::detail::pointer_leave(*owner, native::point(event_x(event), event_y(event)));
        else if (action == LOC_WINENTER)
            native::detail::pointer_hover(owner, native::point(event_x(event), event_y(event)));
        if (action == KBD_USE) {
            owner->on_native_focus(true);
        } else if (action == KBD_DONE) {
            owner->on_native_focus(false);
        } else if (action == ACTION_SCROLL_UP ||
                   action == ACTION_SCROLL_DOWN) {
            owner->on_native_mouse_wheel(native::mouse_wheel_event(
                native::point(event_x(event), event_y(event)),
                action == ACTION_SCROLL_UP ? 24 : -24,
                native::wheel_direction::vertical));
        } else if (action == ACTION_SELECT) {
            if (event_is_down(event))
                xv_set(window, WIN_SET_FOCUS, nullptr);
            const native::detail::window_guard guard(*owner);
            if (auto *table =
                    dynamic_cast<native::table_view *>(owner)) {
                const native::point position(event_x(event), event_y(event));
                if (event_is_down(event) &&
                    native::detail::begin_table_column_drag(*table, position))
                    return NOTIFY_DONE;
                if (!event_is_down(event) &&
                    native::detail::end_table_column_drag(*table, position))
                    return NOTIFY_DONE;
                if (!event_is_down(event))
                    native::detail::handle_table_click(
                        *table,
                        native::point(event_x(event), event_y(event)),
                        event_ctrl_is_down(event),
                        event_shift_is_down(event));
            } else
                owner->on_native_mouse_click(native::mouse_event(
                    native::mouse_button::left,
                    event_is_down(event)
                        ? native::mouse_action::press
                        : native::mouse_action::release,
                    native::point(event_x(event), event_y(event))));
            if (!guard.alive())
                return NOTIFY_DONE;
            if (!event_is_down(event)) {
                if (auto *table =
                        dynamic_cast<native::table_view *>(owner)) {
                    auto *state = state_for(*owner);
                    XEvent *native_event = event_xevent(event);
                    const Time time = native_event
                        ? native_event->xbutton.time
                        : CurrentTime;
                    const auto selected = table->get_selected_rows();
                    const native::table_row_id row = selected.empty()
                        ? native::invalid_table_row_id
                        : selected.back();
                    if (state && time != CurrentTime &&
                        row != native::invalid_table_row_id &&
                        state->last_row == row &&
                        time - state->last_click <= 400) {
                        table->on_native_activate(row);
                        state->last_click = 0;
                        state->last_row =
                            native::invalid_table_row_id;
                    } else if (state) {
                        state->last_click = time;
                        state->last_row = row;
                    }
                }
                if (auto *tree =
                        dynamic_cast<native::tree_view *>(owner)) {
                    auto *state = state_for(*owner);
                    XEvent *native_event = event_xevent(event);
                    const Time time = native_event
                                          ? native_event->xbutton.time
                                          : CurrentTime;
                    const native::tree_view_hit hit = tree->hit_test(
                        native::point(event_x(event), event_y(event)));
                    const native::tree_item_id item = hit.id;
                    if (state && time != CurrentTime &&
                        hit.part == native::tree_view_hit_part::row &&
                        item != native::invalid_tree_item_id &&
                        item == state->last_tree_item &&
                        time - state->last_click <= 400) {
                        tree->on_native_double_click(item);
                        state->last_click = 0;
                        state->last_tree_item =
                            native::invalid_tree_item_id;
                    } else if (state) {
                        state->last_click = time;
                        state->last_tree_item =
                            hit.part == native::tree_view_hit_part::row
                                ? item
                                : native::invalid_tree_item_id;
                    }
                }
                auto *icons = dynamic_cast<native::icon_view *>(owner);
                auto *state = state_for(*owner);
                if (icons && state) {
                    XEvent *native_event = event_xevent(event);
                    const Time time = native_event
                                          ? native_event->xbutton.time
                                          : CurrentTime;
                    const int item = icons->item_at(native::point(
                        event_x(event), event_y(event)));
                    if (item >= 0 && item == state->last_item &&
                        time != CurrentTime &&
                        time - state->last_click <= 400) {
                        icons->on_native_activate(item);
                        state->last_click = 0;
                        state->last_item = -1;
                    } else {
                        state->last_click = time;
                        state->last_item = item;
                    }
                }
            }
        }
        XEvent *native_event = event_xevent(event);
        if (native_event && native_event->type == MotionNotify) {
            owner->on_native_mouse_move(native::point(
                native_event->xmotion.x, native_event->xmotion.y));
        }
        if (native_event && native_event->type == KeyPress) {
            const KeySym symbol =
                XLookupKeysym(&native_event->xkey, 0);
            if (auto *editor =
                    dynamic_cast<native::code_edit *>(owner)) {
                const bool control =
                    (native_event->xkey.state & ControlMask) != 0;
                const bool extend =
                    (native_event->xkey.state & ShiftMask) != 0;
                if (control) {
                    if (symbol == XK_a || symbol == XK_A)
                        editor->on_native_key(
                            native::code_edit_key::select_all);
                    else if (symbol == XK_c || symbol == XK_C)
                        editor->on_native_key(
                            native::code_edit_key::copy);
                    else if (symbol == XK_x || symbol == XK_X)
                        editor->on_native_key(
                            native::code_edit_key::cut);
                    else if (symbol == XK_v || symbol == XK_V)
                        editor->on_native_key(
                            native::code_edit_key::paste);
                    else if (symbol == XK_z || symbol == XK_Z)
                        editor->on_native_key(
                            extend ? native::code_edit_key::redo
                                   : native::code_edit_key::undo);
                } else {
                    navigate(*owner, symbol, extend);
                    const bool command =
                        symbol == XK_Left || symbol == XK_Right ||
                        symbol == XK_Up || symbol == XK_Down ||
                        symbol == XK_Home || symbol == XK_End ||
                        symbol == XK_Page_Up || symbol == XK_Page_Down ||
                        symbol == XK_BackSpace || symbol == XK_Delete ||
                        symbol == XK_Return || symbol == XK_KP_Enter ||
                        symbol == XK_Tab || symbol == XK_Escape;
                    if (!command) {
                        char text[64]{};
                        KeySym translated = NoSymbol;
                        const int count = XLookupString(
                            &native_event->xkey,
                            text,
                            sizeof(text),
                            &translated,
                            nullptr);
                        if (count > 0) {
                            editor->on_native_text_input(std::string(
                                text,
                                static_cast<std::size_t>(count)));
                        }
                    }
                }
            } else {
                navigate(*owner,
                         symbol,
                         (native_event->xkey.state & ShiftMask) != 0);
            }
            if (auto *table =
                    dynamic_cast<native::table_view *>(owner)) {
                char text[64]{};
                KeySym translated = NoSymbol;
                const int count = XLookupString(
                    &native_event->xkey,
                    text,
                    sizeof(text),
                    &translated,
                    nullptr);
                if (count > 0 &&
                    static_cast<unsigned char>(text[0]) > 0x20 &&
                    (native_event->xkey.state & ControlMask) == 0) {
                    table->on_native_type_text(std::string(
                        text, static_cast<std::size_t>(count)));
                }
            }
        }
        if (dynamic_cast<native::code_edit *>(owner) && native_event &&
            (native_event->type == KeyPress ||
             native_event->type == KeyRelease))
            return NOTIFY_DONE;
        return notify_next_event_func(
            window,
            reinterpret_cast<Notify_event>(event),
            argument,
            type);
    }

    void configure_paint_window(
        native::wnd &owner,
        linux::openlook::openlook_collection &state,
        Xv_Window paint_window) {
        if (!paint_window)
            throw std::runtime_error(
                "OpenLook/XView: collection has no paint window.");
        // Resize commonly reuses the same paint window. Reinstalling the
        // safe-event procedure stacks XView notifier interpositions.
        if (state.paint_window == paint_window)
            return;
        if (state.paint_window && state.paint_window != paint_window) {
            linux::openlook::collection_paint_bindings
                .unregister_by_handle(state.paint_window);
        }
        state.paint_window = paint_window;
        linux::openlook::collection_paint_bindings.register_pair(
            paint_window, &owner);
        xv_set(paint_window,
               WIN_NOTIFY_SAFE_EVENT_PROC,
               handle_event,
               WIN_CONSUME_EVENTS,
               KBD_USE,
               KBD_DONE,
               WIN_ASCII_EVENTS,
               WIN_UP_ASCII_EVENTS,
               WIN_META_EVENTS,
               WIN_TOP_KEYS,
               WIN_LEFT_KEYS,
               WIN_RIGHT_KEYS,
               LOC_WINENTER,
               LOC_WINEXIT,
               LOC_MOVE,
               LOC_DRAG,
               WIN_MOUSE_BUTTONS,
               ACTION_SELECT,
               ACTION_SCROLL_UP,
               ACTION_SCROLL_DOWN,
               nullptr,
               WIN_CONSUME_X_EVENT_MASK,
               KeyPressMask | KeyReleaseMask | ButtonPressMask |
                   ButtonReleaseMask | PointerMotionMask,
               nullptr);
    }

    linux::openlook::openlook_collection *create_panel(
        native::wnd &owner) {
        native::point position = owner.get_position();
        native::wnd *child = &owner;
        native::wnd *root = owner.get_parent();
        while (root && !dynamic_cast<native::app_wnd *>(root)) {
            if (auto *split = dynamic_cast<native::split_view *>(root)) {
                const auto pane = child == &split->get_second()
                    ? split->get_second_bounds() : split->get_first_bounds();
                position.x += pane.p.x;
                position.y += pane.p.y;
            }
            position.x = static_cast<native::coord>(
                position.x + root->get_position().x);
            position.y = static_cast<native::coord>(
                position.y + root->get_position().y);
            child = root;
            root = root->get_parent();
        }
        auto *window = dynamic_cast<native::app_wnd *>(root);
        auto *window_state =
            window ? linux::openlook::window_state(window) : nullptr;
        if (!window_state || !window_state->frame) {
            throw std::runtime_error(
                "OpenLook/XView: collection requires a created "
                "top-level parent.");
        }
        const native::rect bounds = owner.get_bounds();
        Panel panel = static_cast<Panel>(xv_create(
            window_state->frame,
            PANEL,
            PANEL_LAYOUT,
            PANEL_HORIZONTAL,
            PANEL_BORDER,
            FALSE,
            PANEL_ACCEPT_KEYSTROKE,
            TRUE,
            PANEL_REPAINT_PROC,
            repaint,
            XV_X,
            position.x,
            XV_Y,
            position.y + window_state->menu_height,
            XV_WIDTH,
            bounds.d.w,
            XV_HEIGHT,
            bounds.d.h,
            XV_SHOW,
            FALSE,
            nullptr));
        if (!panel)
            throw std::runtime_error(
                "OpenLook/XView: failed to create collection panel.");
        Xv_Window paint_window = static_cast<Xv_Window>(xv_get(
            panel, CANVAS_NTH_PAINT_WINDOW, 0));
        if (!paint_window) {
            xv_destroy_safe(panel);
            throw std::runtime_error(
                "OpenLook/XView: collection has no paint window.");
        }
        auto *state = new linux::openlook::openlook_collection();
        state->panel = panel;
        try {
            linux::openlook::wnd_bindings.register_pair(panel, &owner);
            configure_paint_window(owner, *state, paint_window);
            const bool vertical =
                dynamic_cast<native::icon_view *>(&owner) ||
                dynamic_cast<native::tree_view *>(&owner) ||
                dynamic_cast<native::table_view *>(&owner);
            if (vertical) {
                state->vertical_scrollbar = create_scrollbar(panel, false);
                monitor_scrollbar(*state, state->vertical_scrollbar);
            }
            if (dynamic_cast<native::table_view *>(&owner)) {
                state->horizontal_scrollbar = create_scrollbar(panel, true);
                monitor_scrollbar(*state, state->horizontal_scrollbar);
            }
        } catch (...) {
            delete state;
            linux::openlook::collection_paint_bindings
                .unregister_by_handle(paint_window);
            linux::openlook::wnd_bindings.unregister_by_handle(panel);
            xv_destroy_safe(panel);
            throw;
        }
        return state;
    }

    void destroy_panel(native::wnd &owner,
                       linux::openlook::openlook_collection *state) {
        owner.on_native_destroy();
        if (!state)
            return;
        if (state->panel) {
            const Panel content = state->content_panel;
            const Panel panel = state->panel;
            linux::openlook::collection_paint_bindings
                .unregister_by_handle(state->paint_window);
            linux::openlook::wnd_bindings.unregister_by_handle(
                state->panel);
            native::app::post([content, panel] {
                if (content)
                    xv_destroy(content);
                xv_destroy(panel);
            });
        }
        delete state;
    }
} // namespace

namespace linux::openlook
{
    openlook_collection *create_collection_panel(native::wnd &owner) {
        return create_panel(owner);
    }

    void destroy_collection_panel(native::wnd &owner,
                                  openlook_collection *state) {
        destroy_panel(owner, state);
    }

    void repaint_collection(native::wnd &owner,
                            const native::rect &area) {
        openlook_collection *state = state_for(owner);
        if (!state || !area.d.w || !area.d.h)
            return;
        if (auto *editor = dynamic_cast<native::code_edit *>(&owner)) {
            const bool completion = editor->get_completion_visible();
            const bool focus = completion && !state->completion_visible;
            state->completion_visible = completion;
            if (focus) {
                xv_set(state->paint_window, WIN_SET_FOCUS, nullptr);
                editor->on_native_focus(true);
            }
        }
        merge_damage(state->pending_damage, area);
        if (state->repaint_pending)
            return;
        state->repaint_pending = true;
        const Panel panel = state->panel;
        native::app::post([panel] {
            auto *current_owner = wnd_bindings.object_from_handle(panel);
            auto *current = current_owner ? state_for(*current_owner) : nullptr;
            if (!current)
                return;
            current->repaint_pending = false;
            const auto damage = current->pending_damage;
            current->pending_damage = {};
            paint_and_copy(*current_owner, *current, damage);
            // Removing the old page clears its native Panel item area.
            // Restore the new page after that deferred item cleanup.
            // Clear spare row-fitting space too: a moved native list may
            // have painted its provisional border there during creation.
            if (current->content_panel) {
                panel_paint(current->content_panel, PANEL_NO_CLEAR);
                linux::openlook::mask_panel_borders(current->content_panel);
            }
        });
    }

    void resize_collection_panel(native::wnd &owner,
                                 openlook_collection &state,
                                 const native::size &dimensions) {
        if (!state.panel)
            return;
        xv_set(state.panel,
               XV_WIDTH,
               dimensions.w,
               XV_HEIGHT,
               dimensions.h,
               nullptr);
        if (state.content_panel) {
            const auto *tabs = dynamic_cast<native::tab_view *>(&owner);
            const native::rect content = tabs
                ? tabs->get_content_bounds()
                : native::rect(0, 0, dimensions.w, dimensions.h);
            const int panel_x = static_cast<int>(xv_get(
                state.panel, XV_X));
            const int panel_y = static_cast<int>(xv_get(
                state.panel, XV_Y));
            xv_set(state.content_panel,
                   XV_X, panel_x + content.p.x,
                   XV_Y, panel_y + content.p.y,
                   XV_WIDTH, content.d.w,
                   XV_HEIGHT, content.d.h,
                   nullptr);
        }
        configure_paint_window(
            owner,
            state,
            static_cast<Xv_Window>(xv_get(
                state.panel, CANVAS_NTH_PAINT_WINDOW, 0)));
        synchronize_scrollbars(owner, state);
        // XView reports no resize for a Frame-sibling Panel. Report it
        // as the ConfigureNotify-driven X backends do, so content that
        // tracks its viewport fills the newly exposed area.
        owner.on_native_resize(dimensions);
    }

    void synchronize_collection_scrollbars(native::wnd &owner) {
        if (auto *state = state_for(owner))
            synchronize_scrollbars(owner, *state);
    }
} // namespace linux::openlook

namespace native
{
    void accordion::apply_items() { invalidate(); }
    void accordion::create_native() {
        auto *self = this;
        auto *state = create_panel(*self);
        linux::openlook::accordion_bindings.register_pair(self, state);
        self->synchronize_theme_metrics();
        self->refresh();
    }
    void accordion::show_native() {
        auto *state = linux::openlook::accordion_bindings
                          .object_from_handle(
                              this);
        if (!_created || !state || !state->panel)
            throw std::runtime_error(
                "OpenLook/XView: accordion is not created.");
        xv_set(state->panel, XV_SHOW, TRUE, nullptr);
        const Window window = static_cast<Window>(
            xv_get(state->panel, XV_XID));
        if (window != None && linux::openlook::cached_display) {
            XRaiseWindow(linux::openlook::cached_display, window);
            XFlush(linux::openlook::cached_display);
        }
        for (std::size_t index = 0; index < get_item_count(); ++index) {
            accordion_item &item = get_item(index);
            if (item.get_expanded() && item.get_content().get_created())
                item.get_content().show();
        }
    }
    void accordion::destroy_native() {
        if (!_created)
            return;
        auto *self = this;
        auto *state = linux::openlook::accordion_bindings
                          .object_from_handle(self);
        destroy_panel(*self, state);
        linux::openlook::accordion_bindings.unregister_by_handle(self);
    }

    void icon_view::apply_items() { invalidate(); }
    void icon_view::apply_icon_size() { invalidate(); }
    void icon_view::apply_label_mode() { invalidate(); }
    void icon_view::apply_selected_index() { invalidate(); }
    void icon_view::apply_scroll_offset() { invalidate(); }
    void icon_view::create_native() {
        auto *self = this;
        auto *state = create_panel(*self);
        linux::openlook::icon_view_bindings.register_pair(self, state);
        self->synchronize_theme_metrics();
    }
    void icon_view::show_native() {
        auto *state = linux::openlook::icon_view_bindings
                          .object_from_handle(
                              this);
        if (!_created || !state || !state->panel)
            throw std::runtime_error(
                "OpenLook/XView: icon_view is not created.");
        xv_set(state->panel, XV_SHOW, TRUE, nullptr);
        const Window window = static_cast<Window>(
            xv_get(state->panel, XV_XID));
        if (window != None && linux::openlook::cached_display) {
            XRaiseWindow(linux::openlook::cached_display, window);
            XFlush(linux::openlook::cached_display);
        }
    }
    void icon_view::destroy_native() {
        if (!_created)
            return;
        auto *self = this;
        auto *state = linux::openlook::icon_view_bindings
                          .object_from_handle(self);
        destroy_panel(*self, state);
        linux::openlook::icon_view_bindings.unregister_by_handle(self);
    }

} // namespace native
