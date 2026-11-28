//
// Adapts the standard XView File_chooser to portable owner-modal open
// and save dialogs, including native folder navigation and overwrite.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <filesystem>
#include <stdexcept>
#include <string>

#include <native.h>
#include <native/file_dialog.h>
#include <native/save_file_dialog.h>
#include <native/directory_dialog.h>
#include "../../file_filter_match.h"

#include <xview/file_chsr.h>
#include <xview/frame.h>
#include <xview/panel.h>
#include <xview/window.h>
#include <xview/xview.h>

#include "globals.h"
#include "../../file_dialog_accept.h"
#include "window_position.h"

namespace
{
    // Preserve native row painting while matching all portable alternatives.
    // Save panels disable file rows; abbreviated view still shows matches.
    File_chooser_op filter_entry(File_chooser chooser, char *path,
        struct stat *, File_chooser_op, Server_image *, Xv_opaque *, Server_image *) {
        auto *dialog = reinterpret_cast<native::file_dialog *>(
            xv_get(chooser, WIN_CLIENT_DATA));
        if (!dialog || !path) return FILE_CHOOSER_IGNORE;
        std::error_code error;
        if (std::filesystem::is_directory(path, error)) return FILE_CHOOSER_ACCEPT;
        if (dynamic_cast<native::directory_dialog *>(dialog)) return FILE_CHOOSER_IGNORE;
        if (dialog->get_filters().empty()) return FILE_CHOOSER_ACCEPT;
        const auto name = std::filesystem::path(path).filename().string();
        for (const auto &filter : dialog->get_filters())
            for (const auto &pattern : filter.patterns)
                if (native::detail::matches_file_pattern(pattern, name))
                    return FILE_CHOOSER_ACCEPT;
        return FILE_CHOOSER_IGNORE;
    }

    void release_dialog(native::file_dialog *dialog) {
        if (!dialog)
            return;
        auto *state = linux::openlook::file_dialog_bindings
                          .object_from_handle(dialog);
        if (!state)
            return;

        linux::openlook::file_dialog_bindings
            .unregister_by_handle(dialog);
        File_chooser chooser = state->chooser;
        state->chooser = XV_NULL;
        delete state;
        if (chooser) {
            // Safe destruction is queued: late native filtering/close events
            // must not recover a dialog whose C++ lifetime has already ended.
            xv_set(chooser, WIN_CLIENT_DATA, XV_NULL, XV_SHOW, FALSE, nullptr);
            auto button = xv_get(chooser, FILE_CHOOSER_CHILD, FILE_CHOOSER_CANCEL_BUTTON_CHILD);
            if (button) xv_set(button, PANEL_CLIENT_DATA, XV_NULL, nullptr);
            xv_destroy_safe(chooser);
        }
    }

    int open_accepted(File_chooser chooser,
                      char *path,
                      char *,
                      Xv_opaque) {
        auto *dialog = reinterpret_cast<native::file_dialog *>(
            xv_get(chooser, WIN_CLIENT_DATA));
        if (!dialog || !path)
            return XV_ERROR;
        const std::string result(path);
        release_dialog(dialog);
        dialog->on_native_accept({result});
        return XV_OK;
    }

    int save_accepted(File_chooser chooser,
                      char *path,
                      struct stat *) {
        auto *dialog = reinterpret_cast<native::file_dialog *>(
            xv_get(chooser, WIN_CLIENT_DATA));
        if (!dialog || !path)
            return XV_ERROR;
        std::string result(path);
        auto *save = dynamic_cast<native::save_file_dialog *>(dialog);
        release_dialog(dialog);
        if (save) native::detail::complete_file_save(*save, result);
        else dialog->on_native_accept({result});
        return XV_OK;
    }

    void cancel(Panel_item item, Event *) {
        auto *dialog = reinterpret_cast<native::file_dialog *>(
            xv_get(item, PANEL_CLIENT_DATA));
        if (!dialog)
            return;
        release_dialog(dialog);
        dialog->on_native_cancel();
    }

    void close_frame(Frame frame) {
        auto *dialog = reinterpret_cast<native::file_dialog *>(
            xv_get(frame, WIN_CLIENT_DATA));
        if (!dialog)
            return;
        release_dialog(dialog);
        dialog->on_native_cancel();
    }
} // namespace

namespace linux::openlook
{
    void show_file_dialog(native::file_dialog &dialog,
                          bool save,
                          bool directory) {
        native::app_wnd *owner = dialog.get_owner();
        auto *owner_state = owner ? window_state(owner) : nullptr;
        if (!owner_state || !owner_state->frame) {
            throw std::runtime_error(
                "OpenLook/XView: file dialog has no owner frame.");
        }

        auto initial = dialog.get_initial_path();
        std::string document;
        std::error_code error;
        if (!initial.empty() && !std::filesystem::is_directory(initial, error)) {
            if (!directory) document = initial.filename().string();
            initial = initial.parent_path();
        }
        const std::string initial_directory = initial.empty() ? "." : initial.string();
        bool confirm_overwrite = true;
        if (auto *save_dialog =
                dynamic_cast<native::save_file_dialog *>(&dialog)) {
            if (!save_dialog->get_suggested_name().empty())
                document = save_dialog->get_suggested_name();
            confirm_overwrite =
                save_dialog->get_confirm_overwrite();
        }
        File_chooser chooser = static_cast<File_chooser>(xv_create(
            owner_state->frame,
            FILE_CHOOSER,
            FILE_CHOOSER_TYPE,
            save ? FILE_CHOOSER_SAVEAS
                 : directory ? FILE_CHOOSER_SAVE
                             : FILE_CHOOSER_OPEN,
            FRAME_LABEL,
            dialog.get_title().c_str(),
            FRAME_DONE_PROC,
            close_frame,
            WIN_CLIENT_DATA,
            &dialog,
            FILE_CHOOSER_DIRECTORY,
            initial_directory.c_str(),
            FILE_CHOOSER_FILTER_STRING,
            ".*",
            FILE_CHOOSER_FILTER_MASK,
            FC_ALL_MASK,
            FILE_CHOOSER_FILTER_FUNC,
            filter_entry,
            FILE_CHOOSER_ABBREV_VIEW,
            save || directory,
            FILE_CHOOSER_DOC_NAME,
            document.c_str(),
            FILE_CHOOSER_NO_CONFIRM,
            save && !confirm_overwrite,
            FILE_CHOOSER_SAVE_TO_DIR,
            directory,
            nullptr));
        if (!chooser) {
            throw std::runtime_error(
                "OpenLook/XView: failed to create file chooser.");
        }

        auto *state = new openlook_file_dialog;
        state->chooser = chooser;
        state->dialog = &dialog;
        state->save = save || directory;
        if (save || directory) {
            xv_set(chooser,
                   FILE_CHOOSER_NOTIFY_FUNC,
                   save_accepted,
                   nullptr);
        } else {
            xv_set(chooser,
                   FILE_CHOOSER_NOTIFY_FUNC,
                   open_accepted,
                   nullptr);
        }
        try {
            file_dialog_bindings.register_pair(&dialog, state);
        } catch (...) {
            xv_destroy_safe(chooser);
            delete state;
            throw;
        }

        Panel_item cancel_button = static_cast<Panel_item>(xv_get(
            chooser,
            FILE_CHOOSER_CHILD,
            FILE_CHOOSER_CANCEL_BUTTON_CHILD));
        if (cancel_button) {
            xv_set(cancel_button,
                   PANEL_CLIENT_DATA,
                   &dialog,
                   PANEL_NOTIFY_PROC,
                   cancel,
                   nullptr);
        }
        const native::size dimensions(
            static_cast<native::dim>(xv_get(chooser, XV_WIDTH)),
            static_cast<native::dim>(xv_get(chooser, XV_HEIGHT)));
        const native::point owner_position = owner->get_position();
        const native::size owner_dimensions = owner->get_dimensions();
        const native::point preferred(
            owner_position.x +
                (owner_dimensions.w - dimensions.w) / 2,
            owner_position.y +
                (owner_dimensions.h - dimensions.h) / 2);
        const native::point position = constrain_frame_position(
            chooser, preferred, dimensions);
        xv_set(chooser,
               XV_X,
               position.x,
               XV_Y,
               position.y,
               XV_SHOW,
               TRUE,
               WIN_FRONT,
               WIN_SET_FOCUS,
               nullptr);
    }
} // namespace linux::openlook

namespace native
{
    void file_dialog::cancel_native_dialog() {
        release_dialog(this);
    }
} // namespace native
