/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#include "image.hh"

#include <cstring>
#include <X11/xpm.h>

#include "wmdockapp_priv.hh"

namespace wmd {

//
// helper functions
//

#define SPRINTF(fmt, ...) [&](){ char buf[40]; snprintf(buf, sizeof buf, fmt, __VA_ARGS__); return std::string(buf); }()

using Replacements = std::unordered_map<size_t, std::string>;

[[nodiscard]] std::tuple<Pixmap, Pixmap, unsigned int, unsigned int> load_image(Display* dpy, XPM xpm)
{
    auto root = RootWindow(dpy, DefaultScreen(dpy));

    Pixmap mask, pixmap;
    unsigned int w, h;

    XpmAttributes attr {};
    attr.valuemask = 0;
    if (XpmCreatePixmapFromData(dpy, root, xpm, &pixmap, &mask, &attr) != XpmSuccess)
        throw std::runtime_error("Could not load XPM pixmap.");

    Window win; int x, y; unsigned int p1, p2;
    XGetGeometry(dpy, pixmap, &win, &x, &y, &w, &h, &p1, &p2);

    return { pixmap, mask, w, h };
}

[[nodiscard]] XPM transform_xpm(XPM xpm, Replacements const& replacements)
{
    unsigned int w, h, p_, n_colors;
    sscanf(xpm[0], "%u %u %u %u", &w, &h, &n_colors, &p_);

    char** new_xpm = (char **) calloc(h + n_colors + 1, sizeof(char *));

    for (size_t i = 0; i < (h + n_colors + 1); ++i) {
        auto it = replacements.find(i);
        if (it != replacements.end()) {
            new_xpm[i] = (char *) calloc(it->second.size() + 1, 1);
            strcpy(new_xpm[i], it->second.c_str());
        } else {
            new_xpm[i] = (char *) calloc(1, strlen(xpm[i]) + 1);
            strcpy(new_xpm[i], xpm[i]);
        }
    }

    return new_xpm;
}

void free_xpm(XPM xpm)
{
    unsigned int w, h, p_, n_colors;
    sscanf(xpm[0], "%u %u %u %u", &w, &h, &n_colors, &p_);
    for (size_t i = 0; i < (h + n_colors + 1); ++i)
        free(xpm[i]);
    free(xpm);
}

//
// Image
//

Image::~Image()
{
    if (mask != None)
        XFreePixmap(dpy_, mask);
}

Pixmap Image::image([[maybe_unused]] Theme const& theme, Color const& color) const
{
    if (color.p->rgb_color)
        throw std::runtime_error("Changing the color is only permitted for bitmaps.\n");
    return None;
}

//
// Image Color
//

ImageColor::ImageColor(Display* dpy, XPM xpm)
    : Image(dpy, xpm)
{
    auto t = load_image(dpy, xpm);
    pixmap = std::get<0>(t);
    mask = std::get<1>(t);
    w = std::get<2>(t);
    h = std::get<3>(t);
}

Pixmap ImageColor::image(Theme const& theme, Color const& color) const
{
    (void) Image::image(theme, color);
    return pixmap;
}

ImageColor::~ImageColor()
{
    XFreePixmap(dpy_, pixmap);
}

//
// Image LCD
//

ImageLCD::ImageLCD(Display* dpy, XPM xpm)
     : Image(dpy, xpm)
{
    XPM new_xpm = transform_xpm(xpm, {
        { 1, SPRINTF("%c\tc None", xpm_[1][0]) },
    });

    auto t = load_image(dpy, new_xpm);
    mask = std::get<1>(t);
    w = std::get<2>(t);
    h = std::get<3>(t);

    free(new_xpm);
}

Pixmap ImageLCD::image(Theme const& theme, Color const& color) const
{
    (void) Image::image(theme, color);

    Panel panel = color.p->panel;

    auto it = pixmaps_.find(panel);
    if (it != pixmaps_.end())
        return it->second;

    // check image size
    unsigned int w_, h_, p_, n_colors;
    sscanf(xpm_[0], "%u %u %u %u", &w_, &h_, &n_colors, &p_);
    if (n_colors != 5) {
        fprintf(stderr, "Image LCDs should always have 5 colors: background, off, dim, on and bright.");
        abort();
    }

    PanelColors const& pc = theme.panel_colors(panel);
    XPM new_xpm = transform_xpm(xpm_, {
        { 1, SPRINTF("%c\tc None", xpm_[1][0]) },
        { 2, SPRINTF("%c\tc #%02X%02X%02X", xpm_[2][0], pc.lcd_off.r, pc.lcd_off.g, pc.lcd_off.b) },
        { 3, SPRINTF("%c\tc #%02X%02X%02X", xpm_[3][0], pc.lcd_dim.r, pc.lcd_dim.g, pc.lcd_dim.b) },
        { 4, SPRINTF("%c\tc #%02X%02X%02X", xpm_[4][0], pc.lcd_on.r, pc.lcd_on.g, pc.lcd_on.b) },
        { 5, SPRINTF("%c\tc #%02X%02X%02X", xpm_[5][0], pc.lcd_bright.r, pc.lcd_bright.g, pc.lcd_bright.b) },
    });

    auto t = load_image(dpy_, new_xpm);

    free_xpm(new_xpm);

    return pixmaps_.emplace(panel, std::get<0>(t)).first->second;
}

ImageLCD::~ImageLCD()
{
    for (auto const& [k,v]: pixmaps_)
        XFreePixmap(dpy_, v);
}

//
// Bitmap LCD
//

BitmapLCD::BitmapLCD(Display* dpy, XPM xpm)
    :Image(dpy, xpm)
{
    XPM new_xpm = transform_xpm(xpm, {
        { 1, SPRINTF("%c\tc None", xpm_[1][0]) },
    });

    auto t = load_image(dpy, new_xpm);
    mask = std::get<1>(t);
    w = std::get<2>(t);
    h = std::get<3>(t);

    free(new_xpm);
}

Pixmap BitmapLCD::image(Theme const& theme, Color const& color) const
{
    RGBColor const& fg = color.p->rgb_color ? *color.p->rgb_color : theme.color(color.p->panel, color.p->lcd_color);

    auto it = pixmaps_.find(fg);
    if (it != pixmaps_.end())
        return it->second;

    unsigned int w_, h_, p_, n_colors;
    sscanf(xpm_[0], "%u %u %u %u", &w_, &h_, &n_colors, &p_);
    if (n_colors != 2) {
        fprintf(stderr, "Bitmap LCDs should always have 2 colors: background and foreground.");
        abort();
    }

    XPM new_xpm = transform_xpm(xpm_, {
        { 1, SPRINTF("%c\tc None", xpm_[1][0]) },
        { 2, SPRINTF("%c\tc #%02X%02X%02X", xpm_[2][0], fg.r, fg.g, fg.b) },
    });

    auto t = load_image(dpy_, new_xpm);

    free_xpm(new_xpm);

    return pixmaps_.emplace(fg, std::get<0>(t)).first->second;
}

BitmapLCD::~BitmapLCD()
{
    for (auto const& [k,v]: pixmaps_)
        XFreePixmap(dpy_, v);
}

} // wmd
