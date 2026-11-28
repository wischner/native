//
// Declares shared save-name completion and final overwrite confirmation.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#pragma once
#include <filesystem>
#include <string>

namespace native { class save_file_dialog; }
namespace native::detail
{
    // Append the configured suffix only when a nonempty path has none.
    std::filesystem::path add_default_extension(
        const std::filesystem::path &path, const std::string &extension);

    // Append a missing suffix and confirm the final destination if it differs
    // from the name already checked by the native panel; then finish modality.
    void complete_file_save(save_file_dialog &dialog,
                            const std::filesystem::path &requested);
}
