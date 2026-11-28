//
// Declares portable file-dialog wildcard matching without POSIX helpers.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#pragma once

#include <string>
#include <vector>

namespace native::detail
{
    // Split semicolon lists, trim whitespace and canonicalize all-files masks.
    // An empty group means all files; spaces inside a pattern stay literal.
    std::vector<std::string> normalize_file_patterns(
        const std::vector<std::string> &patterns);

    // Match a file name against case-insensitive '*' and '?' wildcards.
    bool matches_file_pattern(std::string pattern, std::string value);
} // namespace native::detail
