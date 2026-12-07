//
// Implements the portable button with the native XView Panel button.
// The SDK routes command captions through OLGX's centered renderer.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <stdexcept>

#include <native.h>
#include <native/button.h>

#include <xview/panel.h>
#include <xview/xview.h>

#include "globals.h"

namespace
{
    void activate(Panel_item item, Event *) {
        auto *owner = reinterpret_cast<native::button *>(
            xv_get(item, PANEL_CLIENT_DATA));
        if (linux::openlook::permit_input(owner))
            owner->on_native_click();
    }
} // namespace

namespace native
{
    void button::apply_text() {
        Panel_item item = static_cast<Panel_item>(
            linux::openlook::wnd_bindings.handle_from_object(this));
        if (!item) {
            throw std::runtime_error(
                "OpenLook/XView: missing button binding.");
        }
        xv_set(item, PANEL_LABEL_STRING, _text.c_str(), nullptr);
        linux::openlook::fit_item_width(item, _bounds.d.w);
    }

    void button::create_native() {
        auto *self = this;
        Panel panel = linux::openlook::parent_panel(self);
        Panel_item item = static_cast<Panel_item>(xv_create(
            panel,
            PANEL_BUTTON,
            PANEL_LABEL_STRING,
            _text.c_str(),
            PANEL_NOTIFY_PROC,
            activate,
            PANEL_CLIENT_DATA,
            self,
            XV_X,
            _bounds.p.x,
            XV_Y,
            _bounds.p.y,
            XV_WIDTH,
            _bounds.d.w,
            XV_HEIGHT,
            _bounds.d.h,
            XV_SHOW,
            FALSE,
            nullptr));
        if (!item) {
            throw std::runtime_error(
                "OpenLook/XView: failed to create button.");
        }
        linux::openlook::wnd_bindings.register_pair(item, self);
        linux::openlook::bind_tab_focus(*self);
        linux::openlook::fit_item_width(item, _bounds.d.w);
    }

    void button::show_native() {
        Panel_item item = static_cast<Panel_item>(
            linux::openlook::wnd_bindings.handle_from_object(
                this));
        if (!_created || !item) {
            throw std::runtime_error(
                "OpenLook/XView: button is not created.");
        }
        xv_set(item, XV_SHOW, TRUE, nullptr);
    }

    void button::destroy_native() {
        if (!_created)
            return;
        auto *self = this;
        Panel_item item = static_cast<Panel_item>(
            linux::openlook::wnd_bindings.handle_from_object(self));
        if (item) {
            linux::openlook::wnd_bindings.unregister_by_handle(item);
            xv_set(item, PANEL_CLIENT_DATA, nullptr, nullptr);
            // Share the frame's posted queue so child cleanup precedes it.
            app::post([item] { xv_destroy(item); });
        }
    }
} // namespace native
