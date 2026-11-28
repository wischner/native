//
// Declares final save-name completion for native panels without extensions.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#pragma once
#include <filesystem>

namespace native { class save_file_dialog; }
namespace native::detail
{
    // Append a missing suffix and confirm the final destination if it differs
    // from the name already checked by the native panel; then finish modality.
    void complete_file_save(save_file_dialog &dialog,
                            const std::filesystem::path &requested);
}
