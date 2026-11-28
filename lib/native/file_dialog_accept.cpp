//
// Confirms the actual save destination after default-extension completion.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include "file_dialog_accept.h"
#include "wnd_peer.h"
#include <native/save_file_dialog.h>
#include <native/message_box.h>

namespace native::detail
{
    std::filesystem::path add_default_extension(
        const std::filesystem::path &path, const std::string &extension) {
        if (path.empty() || extension.empty() || path.has_extension())
            return path;
        auto result = path;
        result += extension.front() == '.' ? extension : "." + extension;
        return result;
    }

    void complete_file_save(save_file_dialog &dialog,
                            const std::filesystem::path &requested) {
        if (requested.empty()) { dialog.on_native_cancel(); return; }
        const auto path = add_default_extension(
            requested, dialog.get_default_extension());
        std::error_code error;
        if (path != requested && dialog.get_confirm_overwrite() &&
            std::filesystem::exists(path, error)) {
            const window_guard guard(dialog);
            const auto answer = message_box::show(*dialog.get_owner(),
                "Replace the existing file?\n" + path.filename().string(),
                "Save File", message_box_buttons::yes_no,
                message_box_icon::question);
            if (!guard.alive()) return;
            if (answer != message_box_result::yes) {
                dialog.on_native_cancel();
                return;
            }
        }
        dialog.on_native_accept({path});
    }
}
