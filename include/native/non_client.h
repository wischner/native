//
// Declares edge-attached non-client elements shared by rulers and status bars.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#pragma once

#include "events.h"
#include "geometry.h"
#include "border.h"

namespace native
{
    class gpx;
    class wnd;

    // Selects the host-window edge occupied by a non-client element.
    enum class window_edge
    {
        top,
        right,
        bottom,
        left
    };

    // Reserves and paints one strip outside a window's laid-out client area.
    class non_client
    {
    public:
        // Attach a strip of the given edge and pixel extent to owner.
        non_client(wnd &owner, window_edge edge, int extent);

        // Detach the strip from its owner and release its space.
        virtual ~non_client();

        // Strips are bound to one owner and cannot be copied.
        non_client(const non_client &) = delete;

        // Strips cannot be copy-assigned.
        non_client &operator=(const non_client &) = delete;

        // Return the host window, or null after that host is destroyed.
        wnd *get_owner() const;

        // Return the occupied edge.
        window_edge get_edge() const;

        // Move the strip to another edge and relayout the owner.
        non_client &set_edge(window_edge edge);

        // Return the non-negative edge thickness in pixels.
        int get_extent() const;

        // Change the edge thickness in pixels and relayout the owner.
        non_client &set_extent(int extent);

        // Return whether the strip is visible and reserves space.
        bool get_visible() const;

        // Show or hide the strip; hidden strips reserve no space.
        non_client &set_visible(bool visible);

        // Return the current host-relative strip bounds.
        rect get_bounds() const;

        // Select visible outer edges without adding a border to a bare strip.
        non_client &set_border_sides(border_sides sides);

        // Return the outer-edge mask; all four edges are enabled by default.
        border_sides get_border_sides() const;

    protected:
        // Paint the strip after the host's client paint handlers.
        virtual void draw(gpx &graphics, const rect &bounds) = 0;

        // Observe host-relative pointer motion for optional tracking.
        virtual void track_pointer(const point &position);

        //
        // Offer a button transition to this strip.
        //
        // Parameters:
        //      event       - Transition in owner-local coordinates.
        //
        // Returns:
        //      Whether the strip took it, keeping it from the client.
        //
        virtual bool pointer_click(const mouse_event &event);

        // Silently clear a gesture on cancellation, hiding or teardown.
        virtual void pointer_cancel();

        // Report whether a gesture holds the pointer, even off the strip.
        virtual bool get_pointer_held() const;

        // Observe visibility or edge-geometry changes in native peers.
        virtual void on_configuration_changed();

        // Repaint this strip without changing its geometry.
        void invalidate() const;

    private:
        friend class wnd;
        friend class status_bar;

        // System footers reserve the outer bottom edge before user strips.
        non_client(wnd &owner, window_edge edge, int extent, bool footer);

        wnd *_owner;
        window_edge _edge;
        int _extent;
        bool _visible;
        bool _footer = false;
        border_sides _border_sides = border_sides::all;
    };
} // namespace native
