/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#include "theme.hh"

#include <cstring>

namespace wmd {

PanelColors const& Theme::panel_colors(Panel panel) const
{
    switch (panel) {
        case Panel::Normal:     return panel_normal;
        case Panel::Backlight:  return panel_backlight;
        case Panel::Warning:    return panel_warning;
        case Panel::Error:      return panel_error;
        default: abort();
    }
}

RGBColor const& Theme::color(Panel panel, LCDColor lcd_color) const
{
    PanelColors const& pc = this->panel_colors(panel);

    RGBColor fg;
    switch (lcd_color) {
        case LCDColor::Off:     return pc.lcd_off;
        case LCDColor::Dim:     return pc.lcd_dim;
        case LCDColor::On:      return pc.lcd_on;
        case LCDColor::Bright:  return pc.lcd_bright;
        default: abort();
    }
}

void Theme::calculate_missing_colors()
{
    auto calculate = [](PanelColors& panel) {
        if (panel.lcd_off.missing)
            panel.lcd_off = RGBColor::calculate(panel.bg, panel.lcd_on, .2);
        if (panel.lcd_dim.missing)
            panel.lcd_dim = RGBColor::calculate(panel.bg, panel.lcd_on, .5);
        if (panel.lcd_bright.missing)
            panel.lcd_bright = RGBColor::calculate(panel.bg, panel.lcd_on, 1.2);
        if (panel.bevel_dark_2.missing)
            panel.bevel_dark_2 = RGBColor::calculate(panel.bg, panel.bevel_dark, 0.9);
        if (panel.bevel_dark_3.missing)
            panel.bevel_dark_3 = RGBColor::calculate(panel.bg, panel.bevel_dark, 0.4);
        if (panel.bevel_dark_4.missing)
            panel.bevel_dark_4 = RGBColor::calculate(panel.bg, panel.bevel_dark, 0.1);
    };

    calculate(panel_normal);
    calculate(panel_backlight);
    calculate(panel_warning);
    calculate(panel_error);

    /*
    RGBColor c = panel_normal.bg; printf("bg      = #%02X %02X %02X *\n", c.r, c.g, c.b);
    c = panel_normal.lcd_off; printf("lcd_off = #%02X %02X %02X\n", c.r, c.g, c.b);
    c = panel_normal.lcd_dim; printf("lcd_dim = #%02X %02X %02X\n", c.r, c.g, c.b);
    c = panel_normal.lcd_on; printf("lcd_on  = #%02X %02X %02X *\n", c.r, c.g, c.b);
    c = panel_normal.lcd_bright; printf("lcd_bri = #%02X %02X %02X\n", c.r, c.g, c.b);
    */
}

RGBColor RGBColor::calculate(RGBColor const& initial, RGBColor const& final, double percentage)
{
    auto calc = [&](double initial_, double final_, double percentage_) -> uint8_t {
        double r = initial_ + ((final_ - initial_) * percentage_);
        if (r < 0)
            return 0;
        else if (r > 255)
            return 255;
        return (uint8_t) r;
    };

    return {
        calc(initial.r, final.r, percentage),
        calc(initial.g, final.g, percentage),
        calc(initial.b, final.b, percentage),
    };
}

void Theme::load_themes_from_toml(toml_datum_t ts, std::string const& path, std::unordered_map<std::string, Theme>& themes)
{
    auto field_incorrect_value = [path](const char* theme_name, const char* field_name) {
        fprintf(stderr, "Field 'theme.%s.%s' is incorrectly formatted in file '%s' -- skipping it.\n", theme_name, field_name, path.c_str());
    };

    auto set_color = [field_incorrect_value](RGBColor& color, toml_datum_t const& t, std::string const& theme_name, const char* field_name) {
        auto node = toml_seek(t, field_name);
        if (node.type == TOML_UNKNOWN)
            return;
        if (node.type != TOML_STRING || strlen(node.u.s) != 7 || node.u.s[0] != '#')
            field_incorrect_value(theme_name.c_str(), field_name);
        std::string str = node.u.s;
        for (size_t i = 1; i <= 6; ++i)
            if (!isalnum(str[i]))
                field_incorrect_value(theme_name.c_str(), field_name);
        color.r = (uint8_t) stoul(str.substr(1, 2), nullptr, 16);
        color.g = (uint8_t) stoul(str.substr(3, 2), nullptr, 16);
        color.b = (uint8_t) stoul(str.substr(5, 2), nullptr, 16);
    };

    auto set_panel = [set_color](PanelColors& panel, toml_datum_t const& tt, std::string const& theme_name, const char* panel_type) {
        auto node = toml_seek(tt, panel_type);
        if (node.type != TOML_TABLE)
            return;
        set_color(panel.lcd_off, node, theme_name, "lcd_off");
        set_color(panel.lcd_dim, node, theme_name, "lcd_dim");
        set_color(panel.lcd_on, node, theme_name, "lcd_on");
        set_color(panel.lcd_bright, node, theme_name, "lcd_bright");
        set_color(panel.bevel_dark, node, theme_name, "bevel_dark_1");
        set_color(panel.bevel_dark_2, node, theme_name, "bevel_dark_2");
        set_color(panel.bevel_dark_3, node, theme_name, "bevel_dark_3");
        set_color(panel.bevel_dark_4, node, theme_name, "bevel_dark_4");
        set_color(panel.bevel_light, node, theme_name, "bevel_light");
        set_color(panel.bg, node, theme_name, "bg");
    };

    for (int i = 0; i < ts.u.tab.size; ++i) {
        std::string theme_name = ts.u.tab.key[i];
        auto t = ts.u.tab.value[i];
        Theme theme;

        if (t.type == TOML_TABLE) {
            if (auto tt = toml_seek(t, "panel"); tt.type == TOML_TABLE) {
                set_panel(theme.panel_normal,    tt, theme_name, "normal");
                set_panel(theme.panel_backlight, tt, theme_name, "backlight");
                set_panel(theme.panel_warning,   tt, theme_name, "warning");
                set_panel(theme.panel_error,     tt, theme_name, "error");
            }
        }

        themes.emplace(theme_name, std::move(theme));
    }
}

} // wmd
