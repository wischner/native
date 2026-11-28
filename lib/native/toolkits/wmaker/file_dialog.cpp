//
// Adapts the standard WINGs file panel to the portable modal-dialog
// result contract. WINGs owns folder navigation and file presentation.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <cstdlib>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <WINGs/WINGs.h>

#include <native/file_dialog.h>
#include <native/save_file_dialog.h>

#include "globals.h"
#include "../../file_dialog_accept.h"
#include "dialog_position.h"

namespace
{
    // WINGs deliberately keeps WMFilePanel opaque, but its stable ABI
    // starts with the panel window. This title is necessary for owned
    // panels because WINGs 0.96 names only ownerless panels itself.
    struct file_panel_prefix
    {
        WMWindow *window;
    };

    std::string initial_path(native::file_dialog &dialog,
                             bool save) {
        std::filesystem::path path =
            dialog.get_initial_path().empty()
                ? std::filesystem::path(".")
                : std::filesystem::path(
                      dialog.get_initial_path());
        if (save) {
            auto *save_dialog =
                dynamic_cast<native::save_file_dialog *>(&dialog);
            if (save_dialog &&
                !save_dialog->get_suggested_name().empty()) {
                path /= save_dialog->get_suggested_name();
            }
        }
        return path.string();
    }

} // namespace

namespace linux::wmaker
{
    void show_file_dialog(native::file_dialog &dialog,
                          bool save,
                          bool directory) {
        native::app_wnd *owner = dialog.get_owner();
        window_state *owner_state = owner ? state(owner) : nullptr;
        if (!owner_state || !owner_state->window) {
            throw std::runtime_error(
                "Window Maker/WINGs: file dialog has no owner.");
        }

        WMFilePanel *panel = save
                                 ? reinterpret_cast<WMFilePanel *>(
                                       WMGetSavePanel(screen))
                                 : reinterpret_cast<WMFilePanel *>(
                                       WMGetOpenPanel(screen));
        if (!panel) {
            dialog.on_native_cancel();
            return;
        }
        // The toolkit caches panels by default. This modal transaction
        // owns its panel and releases the complete native child hierarchy.
        std::unique_ptr<WMFilePanel, decltype(&WMFreeFilePanel)>
            owned_panel(panel, WMFreeFilePanel);
        auto *panel_prefix =
            reinterpret_cast<file_panel_prefix *>(panel);
        WMSetWindowTitle(panel_prefix->window,
                         dialog.get_title().c_str());
        WMSetFilePanelCanChooseFiles(panel, directory ? False : True);
        WMSetFilePanelCanChooseDirectories(panel, directory ? True : False);
        WMSetFilePanelAutoCompletion(panel, True);
        std::vector<std::string> patterns;
        if (!directory) {
            for (const auto &filter : dialog.get_filters())
                patterns.insert(patterns.end(), filter.patterns.begin(), filter.patterns.end());
        }
        std::vector<char *> masks;
        for (auto &pattern : patterns) masks.push_back(pattern.data());
        if (!masks.empty()) masks.push_back(nullptr);
        const std::string path = initial_path(dialog, save);
        position_dialog(panel_prefix->window, owner_state->window);
        const int accepted = WMRunModalFilePanelForDirectory(
            panel,
            owner_state->window,
            path.c_str(),
            nullptr,
            masks.empty() ? nullptr : masks.data());
        finish_position_dialog(panel_prefix->window,
                               owner_state->window);
        WMRaiseWidget(owner_state->window);
        const Window owner_window = WMWidgetXID(owner_state->window);
        if (owner_window != None) {
            XSetInputFocus(display,
                           owner_window,
                           RevertToParent,
                           CurrentTime);
        }
        XFlush(display);
        owner->invalidate();
        if (!accepted) {
            owned_panel.reset();
            dialog.on_native_cancel();
            return;
        }

        char *selected = WMGetFilePanelFileName(panel);
        std::string result = selected ? selected : "";
        if (selected)
            std::free(selected);
        owned_panel.reset();
        if (auto *save_dialog = dynamic_cast<native::save_file_dialog *>(&dialog)) {
            native::detail::complete_file_save(*save_dialog, result);
            return;
        }
        if (result.empty())
            dialog.on_native_cancel();
        else
            dialog.on_native_accept({result});
    }
} // namespace linux::wmaker

namespace native
{
    void file_dialog::cancel_native_dialog() {
        // The modal file-panel call closes its shared panel before
        // returning. There is no retained per-dialog resource.
    }
} // namespace native
