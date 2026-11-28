//
// Verifies compound filename filters in XView's native chooser lists.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include <native.h>
#include "../lib/native/toolkits/openlook/globals.h"
#include <xview/file_chsr.h>
#include <chrono>
#include <fstream>
#include <thread>
#include <set>
#include <iostream>
#include <stdexcept>

// Inspect native file-list rows for both open and save without selecting data.
void check_openlook_file_dialogs(native::app_wnd &owner) {
    namespace fs = std::filesystem;
    const auto fixture = fs::temp_directory_path() /
        ("native-openlook-filters-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(fixture / "nested");
    struct cleanup {
        fs::path path;
        ~cleanup() { std::error_code error; fs::remove_all(path, error); }
    } remove_fixture{fixture};
    for (const auto *name : {"notes.txt", "README.md", "image.png", "unrelated.bin"})
        std::ofstream(fixture / name) << "fixture";
    native::open_file_dialog open(owner);
    native::save_file_dialog save(owner);
    for (auto *dialog : std::vector<native::file_dialog *>{&open, &save}) {
        dialog->set_initial_path(dialog == &open ? fixture / "notes.txt" : fixture).set_filters({
            {"Text", {"*.txt;*.md"}}, {"Images", {"*.png"}}});
        dialog->create(); dialog->show();
        auto *state = linux::openlook::file_dialog_bindings.object_from_handle(dialog);
        for (int frame = 0; frame < 10; ++frame) {
            XSync(linux::openlook::cached_display, False);
            notify_dispatch();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        auto list = xv_get(state->chooser, FILE_CHOOSER_CHILD, FILE_CHOOSER_FILE_LIST_CHILD);
        std::set<std::string> names, enabled;
        const int count = static_cast<int>(xv_get(list, PANEL_LIST_NROWS));
        for (int index = 0; index < count; ++index) {
            const auto *name = reinterpret_cast<const char *>(xv_get(list, PANEL_LIST_STRING, index));
            if (name) names.insert(name);
            if (name && !xv_get(list, PANEL_LIST_INACTIVE, index)) enabled.insert(name);
        }
        // Open disables nonmatches. Save shows matching file rows disabled,
        // retaining OPEN LOOK's convention of typing the destination name.
        const auto &matches = dialog == &open ? enabled : names;
        const bool matched = matches.count("notes.txt") && matches.count("README.md") &&
            matches.count("image.png") && matches.count("nested") &&
            !matches.count("unrelated.bin");
        if (!matched) {
            std::cerr << "Native XView file list:";
            for (const auto &name : names) std::cerr << " [" << name << "]";
            std::cerr << '\n';
        }
        dialog->on_native_cancel();
        notify_dispatch();
        if (!matched) throw std::runtime_error(
            "XView file list must match compound/group alternatives and preserve folders");
    }
}
