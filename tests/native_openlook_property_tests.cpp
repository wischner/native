//
// Checks property-row replacement against actual XView pixels and verifies
// that labels and editors share the same full-row visibility boundary.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include <native.h>
#include "../lib/native/toolkits/openlook/globals.h"
#include "../lib/native/post_backend.h"
#include <X11/Xutil.h>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

extern "C" Notify_value xv_input_pending(Display *, int);

namespace {
    namespace ol = linux::openlook;
    void expect(bool condition, const char *message) {
        if (!condition) throw std::runtime_error(message);
    }
    void pump() {
        for (int i = 0; i < 12; ++i) {
            XSync(ol::cached_display, False);
            xv_input_pending(ol::cached_display, ConnectionNumber(ol::cached_display));
            notify_dispatch();
            native::detail::drain_posted_work();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }
    struct observed_grid : native::property_grid {
        using property_grid::property_grid;
        std::vector<std::string> painted;
        void draw_row(native::gpx &g, native::theme &theme,
                      const native::rect &bounds, const native::property_item &item) override {
            painted.push_back(item.id);
            property_grid::draw_row(g, theme, bounds, item);
        }
    };
    native::text_edit *editor(native::wnd &owner, const std::string &text) {
        for (auto *child : native::detail::wnd_peer_access::children(owner)) {
            if (auto *field = dynamic_cast<native::text_edit *>(child);
                field && field->get_created() && field->get_text() == text) return field;
            if (auto *found = editor(*child, text)) return found;
        }
        return nullptr;
    }
    std::vector<unsigned long> pixels(Panel_item item) {
        const auto panel = xv_get(item, XV_OWNER);
        const auto *r = reinterpret_cast<Rect *>(xv_get(item, XV_RECT));
        XImage *image = XGetImage(ol::cached_display, xv_get(panel, XV_XID),
            r->r_left, r->r_top, r->r_width, r->r_height, AllPlanes, ZPixmap);
        expect(image, "property editor capture is available");
        std::vector<unsigned long> result;
        for (int y = 0; y < image->height; ++y)
            for (int x = 0; x < image->width; ++x)
                result.push_back(XGetPixel(image, x, y));
        XDestroyImage(image);
        return result;
    }
    std::vector<native::property_item> rows() {
        return {{"name", "Name", native::property_kind::text, std::string("Repository name"), {}, true},
                {"type", "Type", native::property_kind::choice, std::string("apt"), {"apt", "rpm-md"}, false},
                {"enabled", "Enabled", native::property_kind::boolean, true, {}, false},
                {"url", "URL", native::property_kind::text, std::string("https://repository.example"), {}, true},
                {"description", "Description", native::property_kind::text, std::string("Repository description"), {}, true}};
    }
    void checks(native::app_wnd &root) {
        observed_grid grid(10, 10, 540, 150);
        grid.set_parent(&root);
        grid.set_items(rows());
        grid.create(); grid.show(); pump();
        for (int repeat = 0; repeat < 5; ++repeat) {
            // A layout/exposure repaint may already be queued when a source
            // selection replaces the complete model in the same event batch.
            grid.set_bounds(grid.get_bounds());
            grid.set_items(rows());
            if (repeat % 2) grid.set_items(rows()); // Several replacements in one notifier batch.
            pump();
            auto *field = editor(grid, "Repository name");
            expect(field, "replacement creates a visible native text editor");
            const auto item = ol::text_edit_bindings.object_from_handle(field)->item;
            expect(xv_get(item, XV_SHOW), "replacement editor remains mapped");
            const auto replaced = pixels(item);
            panel_paint(item, PANEL_NO_CLEAR);
            XSync(ol::cached_display, False);
            expect(replaced == pixels(item), "deferred old-item removal must not erase replacement values");
            // Cover/uncover damage uses XView's expose repaint path, not
            // only Native's explicit invalidation path.
            const auto panel = xv_get(item, XV_OWNER);
            XClearArea(ol::cached_display, xv_get(panel, XV_XID), 0, 0, 0, 0, True);
            pump();
            const auto before = pixels(item);
            panel_paint(item, PANEL_NO_CLEAR);
            XSync(ol::cached_display, False);
            expect(before == pixels(item), "replacing property rows must not erase the new values");
        }
        const auto row = grid.get_row_height();
        grid.set_bounds(native::rect(10, 10, 540, row * 5 + 1)); // Last row is short by one pixel.
        grid.painted.clear();
        grid.set_first_visible_row(0); pump();
        expect(!editor(grid, "Repository description"), "partial editor stays outside the viewport");
        for (const auto &id : grid.painted)
            expect(id != "description", "partial label follows the same visibility rule as its value");
        grid.set_first_visible_row(1); pump();
        expect(editor(grid, "Repository description"), "one-pixel end scroll reveals the complete last row");
        grid.set_bounds(native::rect(10, 10, 540, row * 5 + 2));
        grid.set_first_visible_row(0); pump();
        expect(editor(grid, "Repository description"), "exact-fit last row has an editor without scrolling");
        grid.destroy(); pump();
    }
}
int program(int, char **) {
    int result = 0;
    native::app_wnd root("OPEN LOOK property regression", 20, 20, 580, 220);
    root.on_wnd_create.connect([&] {
        native::app::post([&] {
            try { pump(); checks(root); std::cout << "OPEN LOOK property checks passed\n"; }
            catch (const std::exception &error) { std::cerr << error.what() << '\n'; result = 1; }
            native::app::post([&] { root.destroy(); });
        });
        return true;
    });
    return native::app::run(root) || result ? 1 : 0;
}
