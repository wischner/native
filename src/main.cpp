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
    vision::vision_start_options options;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument(argv[index]);
        if (argument == "--uat-tables")
            options.tables = true;
        else if (argument == "--split-view")
            options.splitter = true;
        else if (argument == "--input-chrome")
            options.input_chrome = true;
        else if (argument == "--properties")
            options.properties = true;
        else if (argument == "--edit-form")
            options.edit_form = true;
        else if (argument == "--settings")
            options.settings = true;
        else if (argument == "--collections")
            options.collections = true;
    }
    vision::vision_window window(options);
    return native::app::run(window);
}
