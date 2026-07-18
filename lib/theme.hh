/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#ifndef WMDOCKAPPS_THEME_HH
#define WMDOCKAPPS_THEME_HH

#include "wmdockapps.hh"

#include <cstdint>

#include "tomlc17.h"

namespace wmd {

struct RGBColor {
    RGBColor() = default;
    RGBColor(uint8_t r_, uint8_t g_, uint8_t b_) : r(r_), g(g_), b(b_), missing(false) {}

    static RGBColor calculate(RGBColor const& initial_, RGBColor const& final_, double percentage_);

    uint8_t r=255, g=255, b=255;
    bool missing = true;
};


struct PanelColors {
    RGBColor bg             {};
    RGBColor lcd_off        {};
    RGBColor lcd_dim        {};
    RGBColor lcd_on         {};
    RGBColor lcd_bright     {};
    RGBColor bevel_dark     { 2, 2, 2 };
    RGBColor bevel_dark_2   {};
    RGBColor bevel_dark_3   {};
    RGBColor bevel_dark_4   {};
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

    void calculate_missing_colors();

    [[nodiscard]] PanelColors const& panel_colors(Panel panel) const;
    [[nodiscard]] RGBColor const& color(Panel panel, LCDColor lcd_color) const;

    static void load_themes_from_toml(toml_datum_t t, std::string const& path, std::unordered_map<std::string, Theme>& themes);
};


} // wmd

#endif //WMDOCKAPPS_THEME_HH
