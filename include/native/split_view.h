//
// Declares a portable two-pane split view with borrowed child windows.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#pragma once

#include "theme.h"
#include "wnd.h"

namespace native
{
    // Selects how a split view arranges its two panes.
    enum class split_orientation
    {
        // The first pane is left of the second pane.
        horizontal,
        // The first pane is above the second pane.
        vertical
    };

    // Presents two borrowed child windows separated by a draggable splitter.
    class split_view : public wnd
    {
    public:
        // Borrow two panes and place the split view at a position.
        split_view(wnd &first,
                   wnd &second,
                   split_orientation orientation =
                       split_orientation::horizontal,
                   coord x = 0,
                   coord y = 0,
                   dim width = 320,
                   dim height = 240);

        // Borrow two panes and place the split view in bounds.
        split_view(wnd &first,
                   wnd &second,
                   split_orientation orientation,
                   const rect &bounds);

        // Destroy the splitter; borrowed panes remain owned by the caller.
        ~split_view() override;

        // Return the borrowed first (left or top) pane.
        wnd &get_first() const;

        // Return the borrowed second (right or bottom) pane.
        wnd &get_second() const;

        // Return whether panes are arranged side by side or stacked.
        split_orientation get_orientation() const;

        // Change the arrangement and relayout both panes.
        split_view &set_orientation(split_orientation orientation);

        // Return the first pane's share of available space, from 0 to 1.
        float get_ratio() const;

        // Set the first pane's share without emitting a user-change event.
        split_view &set_ratio(float ratio);

        // Return the smallest extent the first pane may be given.
        dim get_first_minimum() const;

        // Return the smallest extent the second pane may be given.
        dim get_second_minimum() const;

        // Set both pane minimums along the split axis, in pixels.
        split_view &set_minimums(dim first, dim second);

        // Return the splitter thickness in pixels.
        dim get_splitter_size() const;

        // Change the splitter thickness in pixels.
        split_view &set_splitter_size(dim size);

        // Return the first pane's bounds inside the split view.
        rect get_first_bounds() const;

        // Return the second pane's bounds inside the split view.
        rect get_second_bounds() const;

        // Return the splitter's bounds inside the split view.
        rect get_splitter_bounds() const;

        // Accept a ratio produced by a native splitter drag.
        virtual void on_native_ratio(float ratio);

    protected:
        // Create the backend splitter and attach both borrowed panes.
        void create_native() override;

        // Detach the panes and destroy the backend splitter.
        void destroy_native() override;

        // Show the splitter and both panes.
        void show_native() override;

    public:

        // Emits after the user moves the splitter; programmatic changes are silent.
        signal<float> on_ratio_change;

    protected:
        // Relayout both panes after the split view's bounds change.
        void on_bounds_changed() override;

        // Apply the cached orientation to a created backend splitter.
        virtual void apply_orientation();

        // Apply the cached ratio to a created backend splitter.
        virtual void apply_ratio();

        // Apply the cached pane minimums to a created backend splitter.
        virtual void apply_minimums();

        // Apply the cached splitter thickness to a created backend.
        virtual void apply_splitter_size();

        // Draw the full splitter background.
        virtual void draw_splitter_background(
            gpx &graphics,
            theme &appearance,
            const rect &bounds,
            const theme::state &state);

        // Draw grip marks centered in the splitter.
        virtual void draw_splitter_grip(
            gpx &graphics,
            theme &appearance,
            const rect &bounds,
            const theme::state &state);

    private:
        wnd *_first;
        wnd *_second;
        split_orientation _orientation;
        float _ratio = 0.5f;
        dim _first_minimum = 40;
        dim _second_minimum = 40;
        dim _splitter_size = 6;
        bool _content_hosts_are_panes = false;
        bool _dragging = false;

        void refresh_contents();
        int resolved_first_extent() const;
        float ratio_from_position(const point &position) const;
        void draw(gpx &graphics);
        bool handle_click(const mouse_event &event);
        bool handle_move(const point &position);
    };
} // namespace native
