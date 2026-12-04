//
// Declares a portable paintable child surface. Applications provide all
// client-area painting through the inherited window paint event.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#pragma once

#include <chrono>
#include <cstdint>
#include <string>

#include "custom_control.h"
#include "scrollbar.h"

namespace native
{
    class app_wnd;

    // Stores a signed, large-range content-space scroll position.
    struct canvas_scroll_position
    {
        std::int32_t x = 0;
        std::int32_t y = 0;
    };

    // Stores half-open content bounds independently of screen geometry.
    struct canvas_content_bounds
    {
        std::int32_t x = 0;
        std::int32_t y = 0;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
    };

    // Provides a concrete child window for application-defined painting.
    class canvas : public custom_control
    {
    public:
        // Construct a canvas from scalar bounds.
        canvas(coord x = 0,
               coord y = 0,
               dim width = 320,
               dim height = 240);

        // Construct a canvas from a position and dimensions.
        canvas(const point &position, const size &dimensions);

        // Construct a canvas from complete bounds.
        explicit canvas(const rect &bounds);

        // Destroy the canvas and its native resource if it exists.
        ~canvas() override;

        // Set the scrollable bounds in application content pixels.
        canvas &set_content_bounds(canvas_content_bounds bounds);

        // Give this canvas the keyboard, as a click on it would.
        void focus();

        // Return the configured scrollable content bounds.
        canvas_content_bounds get_content_bounds() const;

        // Set and clamp the content position at the viewport's leading edge.
        canvas &set_scroll_position(canvas_scroll_position position);

        // Return the effective content position at the viewport's leading edge.
        canvas_scroll_position get_scroll_position() const;

        // Set horizontal scrollbar visibility policy.
        canvas &set_horizontal_scrollbar_policy(scrollbar_policy policy);

        // Return horizontal scrollbar visibility policy.
        scrollbar_policy get_horizontal_scrollbar_policy() const;

        // Set vertical scrollbar visibility policy.
        canvas &set_vertical_scrollbar_policy(scrollbar_policy policy);

        // Return vertical scrollbar visibility policy.
        scrollbar_policy get_vertical_scrollbar_policy() const;

        // Return whether the platform frame owns this canvas's scrollbars.
        // Such bars live outside the canvas and reserve no canvas space.
        bool get_window_scrollbars() const;

        // Return whether the horizontal scrollbar is visible, in the canvas
        // or its frame.
        bool get_horizontal_scrollbar_visible() const;

        // Return whether the vertical scrollbar is visible, in the canvas
        // or its frame.
        bool get_vertical_scrollbar_visible() const;

        // Accept a backend-originated absolute scroll position.
        virtual void on_native_scroll(canvas_scroll_position position);

        // Paint the client viewport, non-client strips, and scrollbars.
        void on_native_paint(wnd_paint_event event) override;

        //
        // Accept composed UTF-8 text typed into the focused canvas.
        //
        // Notes:
        //      Composition, shift state, dead keys and the keyboard
        //      layout are already resolved. This is the path for text;
        //      on_key stays the path for physical positions. Backends
        //      deliver text only for presses on_key left unconsumed.
        //
        // Returns:
        //      Whether a connected handler consumed the text.
        //
        virtual bool on_native_text_input(const std::string &utf8);

        // End a scrollbar gesture before dispatching pointer cancellation.
        void on_native_mouse_cancel(mouse_cancel_reason reason) override;

        // Route pointer motion to scrollbar chrome before the client.
        void on_native_mouse_move(const point &position) override;

        // Route button transitions to scrollbar chrome before the client.
        void on_native_mouse_click(mouse_event event) override;

        // Scroll the viewport unless a connected handler consumes the wheel.
        void on_native_mouse_wheel(mouse_wheel_event event) override;

    protected:
        // Create the backend child drawing surface.
        void create_native() override;

        // Destroy the backend child drawing surface.
        void destroy_native() override;

        // Show an already-created canvas.
        void show_native() override;

        // Move toolkit keyboard focus here, where the backend tracks it.
        void focus_native() override;

    public:

        // Emits the effective position after a user-originated scroll.
        signal<canvas_scroll_position> on_scroll;

        // Emits composed UTF-8 text typed while this canvas has focus.
        signal<std::string> on_text_input;

        //
        // Return the client cursor inside the viewport, else an arrow.
        //
        // Notes:
        //      Scrollbars, their corner filler, and non-client strips
        //      are control chrome. An application that chose a
        //      drawing cursor for its content did not choose it for
        //      the chrome it never paints or clicks.
        //
        mouse_cursor get_cursor_at(const point &position) const override;

    protected:
        // Reserve the visible scrollbar edges before rulers and client.
        rect get_chrome_bounds() const override;

        // Reclamp the position after a geometry change.
        void on_bounds_changed() override;

        // Refresh cached scrollbar extents from the active theme.
        void synchronize_theme_metrics() override;

        //
        // Draw one complete scrollbar through the active theme.
        //
        // Notes:
        //      The reserved edge carries both arrow buttons, the page
        //      trough between them, and the thumb. Each part is drawn
        //      with its own hot and pressed state; the supplied state
        //      carries the axis-wide disabled flag and the thumb's.
        //
        virtual void draw_scrollbar(gpx &graphics,
                                    const rect &track,
                                    const rect &thumb,
                                    scrollbar_orientation orientation,
                                    const theme::state &element_state);

    private:
        friend class app_wnd;
        app_wnd *_scroll_host = nullptr;

        // Stores one resolved scrollbar and viewport arrangement.
        struct scroll_geometry
        {
            bool horizontal_visible = false;
            bool vertical_visible = false;
            rect viewport;
            rect horizontal_track;
            rect vertical_track;
            rect corner;
        };

        // Identifies the scrollbar part under a pointer position.
        enum class hit_part
        {
            none,
            horizontal_decrement,
            horizontal_track,
            horizontal_thumb,
            horizontal_increment,
            vertical_decrement,
            vertical_track,
            vertical_thumb,
            vertical_increment
        };

        // Resolve visibility, viewport, and track geometry together.
        scroll_geometry resolve_geometry() const;

        // Return the trough one axis leaves between its arrows.
        rect trough_bounds(const scroll_geometry &geometry,
                           scrollbar_orientation orientation) const;

        // Return the thumb inside a resolved trough for one axis.
        rect thumb_bounds(const scroll_geometry &geometry,
                          scrollbar_orientation orientation) const;

        // Return the part occupied by a canvas-local pointer position.
        hit_part hit_test(const scroll_geometry &geometry,
                          const point &position) const;

        // Store a clamped position and report whether it moved.
        bool apply_scroll(canvas_scroll_position position);

        // Map a track pixel offset back to a content coordinate.
        std::int32_t position_from_track(
            const scroll_geometry &geometry,
            scrollbar_orientation orientation,
            int offset) const;

        canvas_content_bounds _content;
        canvas_scroll_position _scroll;
        scrollbar_policy _horizontal_policy = scrollbar_policy::automatic;
        scrollbar_policy _vertical_policy = scrollbar_policy::automatic;
        int _scrollbar_extent = 16;
        int _scrollbar_min_thumb = 16;
        int _scrollbar_line = 16;
        hit_part _hot = hit_part::none;
        hit_part _pressed = hit_part::none;
        int _drag_offset = 0;

        // Add the click count and held modifiers to a client event.
        void annotate_click(mouse_event &event);

        std::chrono::steady_clock::time_point _last_press;
        point _last_press_position;
        mouse_button _last_press_button = mouse_button::none;
        int _click_count = 0;
    };
} // namespace native
