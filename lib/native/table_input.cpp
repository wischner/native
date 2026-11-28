//
// Implements shared table divider dragging with stable column identities,
// clamped widths and peer-owned gesture and cursor state.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include "table_input.h"

#include <algorithm>
#include <native/table_view.h>

#include "table_render.h"
#include "wnd_peer.h"

namespace native::detail
{
    namespace
    {
        struct table_input_state
        {
            std::optional<mouse_capture> capture;
            table_column_id column = 0;
            int start_x = 0;
            int width = 0;
            bool moved = false;
            bool resizing = false;
            bool cursor_changed = false;
            mouse_cursor cursor = mouse_cursor::arrow;
        };

        // Lazily attach gesture state to the existing window peer.
        table_input_state &state_for(table_view &control) {
            auto *state = peer_state<table_input_state>(control);
            if (!state) {
                state = new table_input_state;
                assign_peer_state(control, state);
            }
            return *state;
        }

        void restore_cursor(table_view &control, table_input_state &state) {
            if (!state.cursor_changed) return;
            state.cursor_changed = false;
            control.set_cursor(state.cursor);
        }

        void resize_cursor(table_view &control, table_input_state &state) {
            if (!state.cursor_changed) {
                state.cursor = control.get_cursor();
                state.cursor_changed = true;
            }
            control.set_cursor(mouse_cursor::resize_horizontal);
        }

        // Copy all gesture values before a notification can destroy the view.
        void update_width(table_view &control,
                          const table_input_state &state, point position) {
            if (!state.moved && position.x == state.start_x) return;
            const auto id = state.column;
            const auto &columns = control.get_columns();
            const auto column = std::find_if(columns.begin(), columns.end(),
                [id](const table_column &value) { return value.id == id; });
            if (column == columns.end() || !column->visible ||
                !column->resizable || !control.get_columns_resizable() ||
                !control.get_header_visible() || !control.get_input_enabled())
                return;
            control.on_native_column_resize(id, static_cast<dim>(std::clamp(
                state.width + position.x - state.start_x,
                static_cast<int>(column->min_width),
                static_cast<int>(column->max_width))));
        }
    }

    bool begin_table_column_drag(table_view &control, point position) {
        int width = 0;
        auto column = table_resize_column_at(control, position, width);
        const bool resizing = column != 0;
        if (!column) column = table_header_column_at(control, position);
        if (!column || !control.get_created()) return false;
        const window_guard guard(control);
        control.on_native_focus(true);
        if (!guard.alive()) return true;
        auto &state = state_for(control);
        if (control.get_mouse_capabilities().drag_capture) {
            std::string error;
            state.capture = control.capture_mouse({}, error);
        }
        state.column = column;
        state.start_x = position.x;
        state.width = width;
        state.moved = false;
        state.resizing = resizing;
        if (resizing) resize_cursor(control, state);
        else restore_cursor(control, state);
        return true;
    }

    bool move_table_column_drag(table_view &control, point position) {
        if (!control.get_created()) return false;
        auto &state = state_for(control);
        if (state.column) {
            state.moved = state.moved ||
                std::abs(position.x - state.start_x) >= (state.resizing ? 1 : 5);
            if (state.resizing) update_width(control, state, position);
            return true;
        }
        int width = 0;
        if (table_resize_column_at(control, position, width))
            resize_cursor(control, state);
        else
            restore_cursor(control, state);
        return false;
    }

    bool end_table_column_drag(table_view &control, point position) {
        auto *state = peer_state<table_input_state>(control);
        if (!state || !state->column) return false;
        table_input_state gesture;
        gesture.column = state->column;
        gesture.start_x = state->start_x;
        gesture.width = state->width;
        gesture.moved = state->moved;
        gesture.resizing = state->resizing;
        state->column = 0;
        state->capture.reset();
        restore_cursor(control, *state);
        if (gesture.resizing) {
            update_width(control, gesture, position);
        } else if (gesture.moved || std::abs(position.x - gesture.start_x) >= 5) {
            if (control.get_columns_reorderable()) {
                const auto target = table_header_column_at(control, position);
                const auto &columns = control.get_columns();
                const auto found = std::find_if(columns.begin(), columns.end(),
                    [target](const table_column &column) { return column.id == target; });
                if (found != columns.end())
                    control.on_native_column_move(gesture.column, found - columns.begin());
            }
        } else if (table_header_column_at(control, position) == gesture.column) {
            control.on_native_sort_request(gesture.column);
        }
        return true;
    }

    bool table_column_dragging(const table_view &control) {
        const auto *state = peer_state<table_input_state>(control);
        return state && state->column;
    }

    void cancel_table_column_drag(table_view &control) {
        if (auto *state = peer_state<table_input_state>(control)) {
            state->column = 0;
            state->capture.reset();
            restore_cursor(control, *state);
        }
    }

    void leave_table_header(table_view &control) {
        if (!table_column_dragging(control))
            cancel_table_column_drag(control);
    }
}
