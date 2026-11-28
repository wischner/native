//
// Declares peer-owned divider gestures for library-painted tables.
// Uses scoped pointer capture where available and host gestures otherwise.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#pragma once

#include <native/geometry.h>

namespace native { class table_view; }

namespace native::detail
{
    // Start a header gesture; dividers resize and header centers reorder.
    bool begin_table_column_drag(table_view &control, point position);
    // Update an active gesture; otherwise update the divider hover cursor.
    bool move_table_column_drag(table_view &control, point position);
    // Finish an active gesture before dispatching ordinary clicks.
    bool end_table_column_drag(table_view &control, point position);
    // Query capture routing without depending on backend-specific state.
    bool table_column_dragging(const table_view &control);
    // Abandon the gesture and restore the caller's pointer shape.
    void cancel_table_column_drag(table_view &control);
    // Restore the pointer on exit unless a divider is still captured.
    void leave_table_header(table_view &control);
}
