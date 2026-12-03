//
// Implements the portable check control with XView PANEL_CHECK_BOX.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <stdexcept>

#include <native.h>
#include <native/check.h>

#include <xview/panel.h>
#include <xview/xview.h>

#include "globals.h"

namespace
{
    void changed(Panel_item item, int value, Event *) {
        auto *owner = reinterpret_cast<native::check *>(
            xv_get(item, PANEL_CLIENT_DATA));
        if (linux::openlook::permit_input(owner)) {
            owner->on_native_checked((value & 1) != 0);
        } else if (owner) {
            xv_set(item,
                   PANEL_VALUE,
                   owner->get_checked() ? 1 : 0,
                   nullptr);
        }
    }

    Panel_item item_for(native::check *owner) {
        return static_cast<Panel_item>(
            linux::openlook::wnd_bindings.handle_from_object(owner));
    }
} // namespace

namespace native
{
    void check::apply_text() {
        Panel_item item = item_for(this);
        if (!item) {
            throw std::runtime_error(
                "OpenLook/XView: missing check binding.");
        }
        xv_set(item,
               PANEL_CHOICE_STRING,
               0,
               _text.c_str(),
               nullptr);
    }

    void check::apply_checked() {
        Panel_item item = item_for(this);
        if (!item) {
            throw std::runtime_error(
                "OpenLook/XView: missing check binding.");
        }
        xv_set(item, PANEL_VALUE, _checked ? 1 : 0, nullptr);
    }

    void check::create_native() {
        auto *self = this;
        Panel panel = linux::openlook::parent_panel(self);
        Panel_item item = static_cast<Panel_item>(xv_create(
            panel,
            PANEL_CHECK_BOX,
            PANEL_CHOICE_STRINGS,
            _text.c_str(),
            nullptr,
            PANEL_VALUE,
            _checked ? 1 : 0,
            PANEL_NOTIFY_PROC,
            changed,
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
                "OpenLook/XView: failed to create check.");
        }
        linux::openlook::wnd_bindings.register_pair(item, self);
        linux::openlook::bind_tab_focus(*self);
    }

    void check::show_native() {
        Panel_item item = item_for(this);
        if (!_created || !item) {
            throw std::runtime_error(
                "OpenLook/XView: check is not created.");
        }
        xv_set(item, XV_SHOW, TRUE, nullptr);
    }

    void check::destroy_native() {
        if (!_created)
            return;
        auto *self = this;
        Panel_item item = item_for(self);
        if (item) {
            linux::openlook::wnd_bindings.unregister_by_handle(item);
            // Retire pixels now, before a replacement editor is created.
            // Destroying a still-visible XView item later clears the new value.
            xv_set(item, XV_SHOW, FALSE, PANEL_CLIENT_DATA, nullptr, nullptr);
            // Share the frame's posted queue so child cleanup precedes it.
            app::post([item] { xv_destroy(item); });
        }
    }
} // namespace native
