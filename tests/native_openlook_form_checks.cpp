//
// Exercises the actual Vision edit form using server-delivered keys and
// native XView focus, including composite fields and traversal wrapping.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include "../src/vision_edit_form.h"
#include "../lib/native/toolkits/openlook/globals.h"
#include "../lib/native/post_backend.h"

#include <X11/keysym.h>
#include <array>
#include <chrono>
#include <dlfcn.h>
#include <stdexcept>
#include <thread>

extern "C" Notify_value xv_input_pending(Display *, int);

namespace
{
    namespace ol = linux::openlook;

    void pump() {
        for (int i = 0; i < 12; ++i) {
            XSync(ol::cached_display, False);
            xv_input_pending(ol::cached_display,
                             ConnectionNumber(ol::cached_display));
            notify_dispatch();
            native::detail::drain_posted_work();
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }

    // Resolve the actual X focus and Panel caret, not portable focus caches.
    native::wnd *focused(vision::feature_edit_form &form) {
        Window window = None;
        int revert = 0;
        XGetInputFocus(ol::cached_display, &window, &revert);
        auto *state = ol::window_state(&form);
        for (int index = 1;; ++index) {
            auto panel = xv_get(state->frame, FRAME_NTH_SUBWINDOW, index);
            if (!panel)
                break;
            if (!xv_get(panel, XV_IS_SUBTYPE_OF, PANEL))
                continue;
            if (Window(xv_get(panel, XV_XID)) == window) {
                const auto item = xv_get(panel, PANEL_CARET_ITEM);
                auto *owner = ol::wnd_bindings.object_from_handle(item);
                // Editable combo text is the companion of its bound choice.
                if (!owner && item)
                    owner = reinterpret_cast<native::combo_box *>(
                        xv_get(item, PANEL_CLIENT_DATA));
                if (auto *combo = dynamic_cast<native::combo_box *>(owner)) {
                    auto *binding = ol::combo_box_bindings.object_from_handle(combo);
                    if (binding->text != item)
                        throw std::runtime_error("editable combo focused its arrow, not text");
                }
                while (owner && !owner->get_tab_order())
                    owner = owner->get_parent();
                return owner;
            }
            for (auto item = xv_get(panel, PANEL_FIRST_ITEM); item;
                 item = xv_get(item, PANEL_NEXT_ITEM)) {
                auto *owner = ol::wnd_bindings.object_from_handle(item);
                auto *editor = dynamic_cast<native::text_edit *>(owner);
                if (!editor || editor->get_mode() != native::text_edit_mode::multi_line)
                    continue;
                const auto view = xv_get(item, PANEL_ITEM_NTH_WINDOW, 0);
                if (view && Window(xv_get(view, XV_XID)) == window)
                    return owner;
            }
        }
        return nullptr;
    }
}

void check_openlook_form(native::app_wnd &root) {
    vision::feature_edit_form form(root);
    form.open();
    pump();
    void *library = dlopen("libXtst.so.6", RTLD_NOW | RTLD_LOCAL);
    using key_proc = int (*)(Display *, unsigned, Bool, unsigned long);
    auto send = library ? reinterpret_cast<key_proc>(
        dlsym(library, "XTestFakeKeyEvent")) : nullptr;
    if (!send)
        throw std::runtime_error("XTest unavailable for edit form traversal");
    const auto key = [&](KeySym symbol, bool shift = false) {
        const auto modifier = XKeysymToKeycode(ol::cached_display, XK_Shift_L);
        if (shift) send(ol::cached_display, modifier, True, 0);
        const auto code = XKeysymToKeycode(ol::cached_display, symbol);
        send(ol::cached_display, code, True, 0);
        send(ol::cached_display, code, False, 0);
        if (shift) send(ol::cached_display, modifier, False, 0);
        pump();
    };
    const auto expect_order = [&](unsigned expected) {
        auto *owner = focused(form);
        const auto actual = owner ? owner->get_tab_order() : 0;
        if (actual != expected)
            throw std::runtime_error("Vision form expected tab order " +
                std::to_string(expected) + ", got " + std::to_string(actual));
    };
    expect_order(1);
    constexpr std::array<unsigned, 11> order{1, 2, 3, 5, 6, 7, 8, 9, 10, 11, 12};
    for (int cycle = 0; cycle < 2; ++cycle) {
        for (std::size_t i = 1; i <= order.size(); ++i) {
            key(XK_Tab);
            expect_order(order[i % order.size()]);
        }
        for (std::size_t i = 1; i <= order.size(); ++i) {
            key(XK_Tab, true);
            expect_order(order[(order.size() - i) % order.size()]);
        }
    }
    // Native editing still reaches the combo after portable key routing.
    for (int i = 0; i < 5; ++i) key(XK_Tab);
    expect_order(7);
    auto *city = dynamic_cast<native::combo_box *>(focused(form));
    const auto before = city->get_text();
    key(XK_x);
    if (city->get_text() == before)
        throw std::runtime_error("City stopped accepting native text input");
    for (int i = 0; i < 3; ++i) key(XK_Tab);
    expect_order(10);
    key(XK_space);
    auto *optional = dynamic_cast<native::check *>(focused(form));
    if (!optional || !optional->get_checked())
        throw std::runtime_error("Include optional field did not toggle");
    for (int i = 0; i < 3; ++i) key(XK_Tab);
    expect_order(1);
    for (unsigned i = 1; i <= 12; ++i) {
        key(XK_Tab);
        expect_order(i % 12 + 1);
    }
    for (unsigned i = 1; i <= 12; ++i) {
        key(XK_Tab, true);
        expect_order((12 - i) % 12 + 1);
    }
    dlclose(library);
    form.destroy();
    pump();
}
