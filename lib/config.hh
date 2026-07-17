#ifndef WMDOCKAPPS_CONFIG_HH
#define WMDOCKAPPS_CONFIG_HH

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>

namespace wmd {

struct RGBColor {
    RGBColor() = default;
    RGBColor(uint8_t r_, uint8_t g_, uint8_t b_) : r(r_), g(g_), b(b_), missing(false) {}

    // static RGBColor calculate(RGBColor const& inital, RGBColor const& final, double percentage);

    uint8_t r=255, g=255, b=255;
    bool missing = true;
};


struct PanelColors {
    RGBColor bg             {};
    RGBColor lcd_off        { 122, 130, 117 };  // TODO
    RGBColor lcd_dim        { 82, 90, 82 };     // TODO
    RGBColor lcd_on         { 33, 40, 33 };     // TODO
    RGBColor lcd_bright     { 0, 0, 0 };        // TODO
    RGBColor bevel_dark_1   { 2, 2, 2 };
    RGBColor bevel_dark_2   { 19, 19, 19 };     // TODO
    RGBColor bevel_dark_3   { 72, 76, 70 };     // TODO
    RGBColor bevel_dark_4   { 110, 198, 59 };   // TODO
    RGBColor bevel_light    { 222, 222, 222 };
};

struct Theme {

    PanelColors panel_normal = {
        .bg     = { 142, 150, 138 },
        .lcd_on = { 33, 40, 33 },
    };
    PanelColors panel_backlight = {
        .bg     = { 110, 198, 59 },
        .lcd_on = { 33, 40, 33 },
    };
    PanelColors panel_warning = {
        .bg     = { 255, 165, 0 },
        .lcd_on = { 33, 40, 33 },
    };
    PanelColors panel_error = {
        .bg     = { 210, 102, 97 },
        .lcd_on = { 33, 40, 33 },
    };
};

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
