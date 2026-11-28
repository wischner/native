//
// Implements portable case-insensitive file-dialog wildcard matching.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include "file_filter_match.h"

#include <algorithm>
#include <cctype>

namespace
{
    void fold_ascii(std::string &value) {
        std::transform(value.begin(),
                       value.end(),
                       value.begin(),
                       [](unsigned char character) {
                           return static_cast<char>(
                               std::tolower(character));
                       });
    }
} // namespace

namespace native::detail
{
    std::vector<std::string> normalize_file_patterns(
        const std::vector<std::string> &patterns) {
        std::vector<std::string> result;
        for (const auto &list : patterns) {
            std::size_t begin = 0;
            while (begin <= list.size()) {
                const auto end = list.find(';', begin);
                auto pattern = list.substr(begin, end - begin);
                const auto first = pattern.find_first_not_of(" \t\r\n");
                if (first != std::string::npos) {
                    pattern = pattern.substr(first,
                        pattern.find_last_not_of(" \t\r\n") - first + 1);
                    if (pattern == "*.*") pattern = "*";
                    if (std::find(result.begin(), result.end(), pattern) == result.end())
                        result.push_back(std::move(pattern));
                }
                if (end == std::string::npos) break;
                begin = end + 1;
            }
        }
        if (result.empty()) result.push_back("*");
        return result;
    }

    bool matches_file_pattern(std::string pattern, std::string value) {
        fold_ascii(pattern);
        fold_ascii(value);
        std::size_t pattern_index = 0;
        std::size_t value_index = 0;
        std::size_t star = std::string::npos;
        std::size_t retry = 0;
        while (value_index < value.size()) {
            if (pattern_index < pattern.size() &&
                (pattern[pattern_index] == '?' ||
                 pattern[pattern_index] == value[value_index])) {
                ++pattern_index;
                ++value_index;
            } else if (pattern_index < pattern.size() &&
                       pattern[pattern_index] == '*') {
                star = pattern_index++;
                retry = value_index;
            } else if (star != std::string::npos) {
                pattern_index = star + 1;
                value_index = ++retry;
            } else {
                return false;
            }
        }
        while (pattern_index < pattern.size() &&
               pattern[pattern_index] == '*') {
            ++pattern_index;
        }
        return pattern_index == pattern.size();
    }
} // namespace native::detail
