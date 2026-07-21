/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#ifndef WMDOCKAPPS_CONFIG_HH
#define WMDOCKAPPS_CONFIG_HH

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <variant>

#include "theme.hh"

namespace wmd {

using ArgValue = std::variant<bool, int, double, std::string>;

struct Config {
    Config(int argc, char* argv[], std::vector<CustomArg> const& args, const char* name, const char* description);

    std::optional<std::string> display {};

    [[nodiscard]] Theme const& theme() const { return selected_theme_; }
    [[nodiscard]] std::unordered_map<std::string, ArgValue> const& custom_options() const { return custom_options_; }

private:
    static constexpr const char* DEFAULT_THEME_NAME = "lcd";

    Theme selected_theme_;
    std::unordered_map<std::string, Theme> themes_;
    std::string default_theme = DEFAULT_THEME_NAME;

    std::unordered_map<std::string, ArgValue> custom_options_;

    void read_config_file(std::string const& path);
    void read_config_files(std::optional<std::string> alternate_path);

    void reconcile_theme();

    bool check_custom_option(std::vector<CustomArg> const& args, int c);
};

}

#endif //WMDOCKAPPS_CONFIG_HH
