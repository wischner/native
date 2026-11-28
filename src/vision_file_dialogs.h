//
// Declares Vision's portable file-dialog acceptance window.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#pragma once
#include <filesystem>

namespace vision
{
    // Run open/save/folder acceptance against an optional starting directory.
    int run_file_dialogs(const std::filesystem::path &initial);
}
