//
// Stores typed settings in an XDG per-application text file, with ordered
// XDG_CONFIG_DIRS defaults. All Linux toolkits, including GEMix, share this
// OS-level policy. Quoted UTF-8 strings, booleans and decimal numbers keep
// the file inspectable without introducing a toolkit or schema dependency.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include "../posix/configuration_file.h"

#include <charconv>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string_view>

namespace
{
    namespace fs = std::filesystem;
    using namespace native::detail;
    using native::configuration_scope;

    std::string environment(const char *name) {
        const char *value = std::getenv(name);
        return value ? value : "";
    }

    fs::path user_path(const std::string &application) {
        fs::path root(environment("XDG_CONFIG_HOME"));
        if (!root.is_absolute()) {
            root = environment("HOME");
            if (!root.is_absolute())
                throw std::runtime_error("Configuration requires an absolute XDG_CONFIG_HOME or HOME.");
            root /= ".config";
        }
        return root / application / "settings.ini";
    }

    std::vector<fs::path> system_paths(const std::string &application) {
        auto directories = environment("XDG_CONFIG_DIRS");
        if (directories.empty()) directories = "/etc/xdg";
        std::istringstream input(directories);
        std::vector<fs::path> result;
        std::string part;
        while (std::getline(input, part, ':')) {
            fs::path root(part);
            if (root.is_absolute())
                result.push_back(root / application / "settings.ini");
        }
        return result;
    }

    void quote(std::ostream &output, const std::string &text) {
        output << '"';
        for (const char c : text) {
            switch (c) {
            case '\\': output << "\\\\"; break;
            case '"': output << "\\\""; break;
            case '\n': output << "\\n"; break;
            case '\r': output << "\\r"; break;
            case '\t': output << "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 32 || c == 127) {
                    constexpr char digits[] = "0123456789abcdef";
                    const auto byte = static_cast<unsigned char>(c);
                    output << "\\x" << digits[byte >> 4] << digits[byte & 15];
                } else output << c;
            }
        }
        output << '"';
    }

    class xdg_configuration final : public configuration_file_backend
    {
    public:
        explicit xdg_configuration(const std::string &application, configuration_scope scope)
            : configuration_file_backend(
                scope == configuration_scope::system
                    ? fs::path("/etc/xdg") / application / "settings.ini" : user_path(application),
                scope == configuration_scope::system
                    ? std::vector<fs::path>{} : system_paths(application),
                scope == configuration_scope::system) {}

    private:
        configuration_entries decode(std::span<const char> bytes) override {
            return parse_configuration_text(std::string_view(bytes.data(), bytes.size()));
        }

        std::vector<char> encode(const configuration_entries &entries) override {
            std::ostringstream output;
            output.imbue(std::locale::classic());
            output << "# Native settings\n";
            for (const auto &[key, value] : entries) {
                output << key << " = ";
                if (const auto *text = std::get_if<std::string>(&value)) quote(output, *text);
                else if (const auto *flag = std::get_if<bool>(&value)) output << (*flag ? "true" : "false");
                else if (const auto *integer = std::get_if<std::int64_t>(&value)) output << *integer;
                else output << std::scientific << std::setprecision(
                    std::numeric_limits<double>::max_digits10) << std::get<double>(value);
                output << '\n';
            }
            const auto text = output.str();
            return {text.begin(), text.end()};
        }
    };
}

namespace native::detail
{
    std::shared_ptr<configuration_backend> make_configuration_backend(
        const std::string &application, configuration_scope scope) {
        return std::make_shared<xdg_configuration>(application, scope);
    }
}
