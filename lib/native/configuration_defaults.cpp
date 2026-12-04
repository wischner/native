//
// Parses Native text settings for shipped defaults on every platform.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include "configuration_backend.h"
#include <array>
#include <charconv>
#include <fstream>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace
{
    using namespace native::detail;
    using configuration_entries = std::map<std::string, configuration_value>;
    std::string_view trim(std::string_view text) {
        const auto first = text.find_first_not_of(" \t\r");
        if (first == std::string_view::npos) return {};
        const auto last = text.find_last_not_of(" \t\r");
        return text.substr(first, last - first + 1);
    }

    [[noreturn]] void malformed() {
        throw std::runtime_error("Malformed configuration settings.ini.");
    }

    std::string unquote(std::string_view text) {
        if (text.size() < 2 || text.back() != '"') malformed();
        std::string result;
        for (std::size_t i = 1; i + 1 < text.size(); ++i) {
            char c = text[i];
            if (c == '"' || static_cast<unsigned char>(c) < 32) malformed();
            if (c == '\\') {
                if (++i + 1 >= text.size()) malformed();
                switch (text[i]) {
                case '\\': c = '\\'; break;
                case '"': c = '"'; break;
                case 'n': c = '\n'; break;
                case 'r': c = '\r'; break;
                case 't': c = '\t'; break;
                case 'x': {
                    if (i + 3 >= text.size()) malformed();
                    unsigned byte = 0;
                    const char *begin = text.data() + i + 1;
                    const auto parsed = std::from_chars(begin, begin + 2, byte, 16);
                    if (parsed.ec != std::errc{} || parsed.ptr != begin + 2) malformed();
                    c = static_cast<char>(byte);
                    i += 2;
                    break;
                }
                default: malformed();
                }
            }
            result.push_back(c);
        }
        return result;
    }

    // Parse a complete decimal floating value independent of the user's
    // locale. Apple libc++ and older cross toolchains lack floating
    // charconv, so those fall back to a classic-locale stream; the template
    // keeps the unavailable overload out of their instantiation.
    template<typename number>
    bool parse_floating(std::string_view text, number &value) {
        if constexpr (requires { std::from_chars(text.data(), text.data() + text.size(),
                                                 value, std::chars_format::general); }) {
            const auto parsed = std::from_chars(text.data(), text.data() + text.size(),
                value, std::chars_format::general);
            return parsed.ec == std::errc{} && parsed.ptr == text.data() + text.size();
        } else {
            std::istringstream stream{std::string(text)};
            stream.imbue(std::locale::classic());
            stream >> std::noskipws >> value;
            return !stream.fail() && stream.eof();
        }
    }

    configuration_value parse_value(std::string_view text) {
        if (text.empty()) malformed();
        if (text.front() == '"') return unquote(text);
        if (text == "true") return true;
        if (text == "false") return false;
        if (text.find_first_of(".eE") != std::string_view::npos) {
            double result = 0;
            if (!parse_floating(text, result)) malformed();
            return result;
        }
        std::int64_t result = 0;
        const auto parsed = std::from_chars(text.data(), text.data() + text.size(), result);
        if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size()) malformed();
        return result;
    }
}

namespace native::detail
{
    std::map<std::string, configuration_value> parse_configuration_text(std::string_view text) {
        std::istringstream input{std::string(text)};
        configuration_entries result;
        std::string line;
        while (std::getline(input, line)) {
            auto line_text = trim(line);
            if (line_text.empty() || line_text.front() == '#' || line_text.front() == ';') continue;
            const auto equals = line_text.find('=');
            if (equals == std::string_view::npos) malformed();
            const std::string key(trim(line_text.substr(0, equals)));
            auto value = parse_value(trim(line_text.substr(equals + 1)));
            if (!result.emplace(key, std::move(value)).second) malformed();
        }
        if (result.size() > 1024)
            throw std::runtime_error("Too many configuration keys.");
        for (const auto &[name, value] : result) {
            validate_configuration_name(name);
            validate_configuration_value(value);
        }
        return result;
    }

    std::optional<configuration_value> read_configuration_defaults(
        const std::filesystem::path &path, const std::string &key) {
        if (path.empty()) return std::nullopt;
        std::ifstream file(path, std::ios::binary);
        if (!file) throw std::runtime_error("Cannot open configuration defaults: " + path.string());
        std::string bytes;
        std::array<char, 4096> chunk{};
        while (file) {
            file.read(chunk.data(), chunk.size());
            const auto count = static_cast<std::size_t>(file.gcount());
            if (count > configuration_file_limit - bytes.size())
                throw std::runtime_error("Configuration defaults exceed one MiB.");
            bytes.append(chunk.data(), count);
        }
        if (!file.eof() || file.bad())
            throw std::runtime_error("Cannot read configuration defaults: " + path.string());
        const auto result = parse_configuration_text(bytes);
        const auto found = result.find(key);
        return found == result.end() ? std::optional<configuration_value>{} : found->second;
    }
}
