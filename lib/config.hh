#ifndef WMDOCKAPPS_CONFIG_HH
#define WMDOCKAPPS_CONFIG_HH

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>

#include "theme.hh"

namespace wmd {

struct Config {
    Config(int argc, char* argv[], const char* name, const char* description);

    std::optional<std::string> display {};

    [[nodiscard]] Theme const& theme() const { return selected_theme_; }

private:
    static constexpr const char* DEFAULT_THEME_NAME = "lcd";

    Theme selected_theme_;
    std::unordered_map<std::string, Theme> themes_;
    std::string default_theme = DEFAULT_THEME_NAME;

    void read_config_file(std::string const& path);
    void read_config_files(std::optional<std::string> alternate_path);

    void reconcile_theme();
};

}

#endif //WMDOCKAPPS_CONFIG_HH
