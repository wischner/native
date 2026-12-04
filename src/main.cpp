//
// Starts the Vision feature demonstration through the portable Native
// application entry point.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include "worker_shutdown.h"
#include "vision_window.h"
#include "infinity_window.h"
#include "vision_mouse_shaders.h"
#include "vision_retro_terminal.h"
#include "vision_new_features.h"
#include "vision_file_dialogs.h"
#include "vision_workbench.h"
#include <iostream>
#include <chrono>
#include <thread>

#include <string_view>

#include <native.h>

int program(int argc, char **argv) {
    const vision::worker_shutdown shutdown;
    if (argc > 1 && std::string_view(argv[1]) == "--native-process-child") {
        for (int i = 2; i < argc; ++i) std::cout << argv[i] << "|";
        std::cerr << "helper error stream";
        std::this_thread::sleep_for(std::chrono::seconds(2));
        return 7;
    }
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]) == "--infinity-test") {
            vision::infinity_window window;
            return native::app::run(window);
        }
    }
    for (int i = 1; i < argc; ++i)
        if (std::string_view(argv[i]) == "--mouse-shaders")
            return vision::run_mouse_shaders();
    for (int i = 1; i < argc; ++i)
        if (std::string_view(argv[i]) == "--retro-terminal")
            return vision::run_retro_terminal(argc, argv);
    for (int i = 1; i < argc; ++i)
        if (std::string_view(argv[i]) == "--new-features")
            return vision::run_new_features(argc, argv);
    for (int i = 1; i < argc; ++i)
        if (std::string_view(argv[i]) == "--uat-workbench")
            return vision::run_workbench();
    for (int i = 1; i < argc; ++i)
        if (std::string_view(argv[i]) == "--uat-files")
            return vision::run_file_dialogs(i + 1 < argc
                ? std::filesystem::path(argv[i + 1]) : std::filesystem::path{});
    bool open_tables = false;
    bool open_splitter = false;
    bool open_input_chrome = false;
    bool open_properties = false;
    bool open_settings = false;
    bool open_edit_form = false;
    bool open_collections = false;
    for (int index = 1; index < argc; ++index) {
        if (std::string_view(argv[index]) == "--uat-tables")
            open_tables = true;
        else if (std::string_view(argv[index]) == "--split-view")
            open_splitter = true;
        else if (std::string_view(argv[index]) == "--input-chrome")
            open_input_chrome = true;
        else if (std::string_view(argv[index]) == "--properties")
            open_properties = true;
        else if (std::string_view(argv[index]) == "--edit-form")
            open_edit_form = true;
        else if (std::string_view(argv[index]) == "--settings")
            open_settings = true;
        else if (std::string_view(argv[index]) == "--collections")
            open_collections = true;
    }
    vision::vision_window window(open_splitter, open_input_chrome, open_properties, open_settings, open_edit_form, open_tables, open_collections);
    return native::app::run(window);
}
