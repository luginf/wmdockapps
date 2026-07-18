#include "image.hh"

#include <cstring>
#include <X11/xpm.h>

namespace wmd {

//
// helper functions
//

#define SPRINTF(fmt, ...) [this](){ char buf[40]; snprintf(buf, sizeof buf, fmt, __VA_ARGS__); return std::string(buf); }()
#define SPRINTV(capt, fmt, ...) [this, capt](){ char buf[40]; snprintf(buf, sizeof buf, fmt, __VA_ARGS__); return std::string(buf); }()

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

Pixmap ImageColor::image([[maybe_unused]] Theme const& theme, [[maybe_unused]] Panel panel, [[maybe_unused]] LCDColor color) const
{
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

Pixmap ImageLCD::image(Theme const& theme, Panel panel, [[maybe_unused]] LCDColor color) const
{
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

    auto const& off    = theme.panel_normal.lcd_off;
    auto const& dim    = theme.panel_normal.lcd_dim;
    auto const& on     = theme.panel_normal.lcd_on;
    auto const& bright = theme.panel_normal.lcd_bright;

    XPM new_xpm = transform_xpm(xpm_, {
        { 1, SPRINTF("%c\tc None", xpm_[1][0]) },
        { 2, SPRINTV(off,    "%c\tc #%02X%02X%02X", xpm_[2][0], off.r, off.g, off.b) },
        { 3, SPRINTV(dim,    "%c\tc #%02X%02X%02X", xpm_[3][0], dim.r, dim.g, dim.b) },
        { 4, SPRINTV(on,     "%c\tc #%02X%02X%02X", xpm_[4][0], on.r, on.g, on.b) },
        { 5, SPRINTV(bright, "%c\tc #%02X%02X%02X", xpm_[5][0], bright.r, bright.g, bright.b) },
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

Pixmap BitmapLCD::image(Theme const& theme, Panel panel, LCDColor color) const
{
    auto it = pixmaps_.find({ panel, color });
    if (it != pixmaps_.end())
        return it->second;

    unsigned int w_, h_, p_, n_colors;
    sscanf(xpm_[0], "%u %u %u %u", &w_, &h_, &n_colors, &p_);
    if (n_colors != 2) {
        fprintf(stderr, "Bitmap LCDs should always have 2 colors: background and foreground.");
        abort();
    }

    // find panel and colors
    PanelColors const* pc;
    switch (panel) {
        case Panel::Normal:     pc = &theme.panel_normal;    break;
        case Panel::Backlight:  pc = &theme.panel_backlight; break;
        case Panel::Warning:    pc = &theme.panel_warning;   break;
        case Panel::Error:      pc = &theme.panel_error;     break;
        default: abort();
    }

    RGBColor fg;
    switch (color) {
        case LCDColor::Off:     fg = pc->lcd_off; break;
        case LCDColor::Dim:     fg = pc->lcd_dim; break;
        case LCDColor::On:      fg = pc->lcd_on; break;
        case LCDColor::Bright:  fg = pc->lcd_bright; break;
        default: abort();
    }

    XPM new_xpm = transform_xpm(xpm_, {
        { 1, SPRINTF("%c\tc None", xpm_[1][0]) },
        { 2, SPRINTV(fg, "%c\tc #%02X%02X%02X", xpm_[2][0], fg.r, fg.g, fg.b) },
    });

    auto t = load_image(dpy_, new_xpm);

    free_xpm(new_xpm);

    return pixmaps_.emplace(std::make_pair(panel, color), std::get<0>(t)).first->second;
}

BitmapLCD::~BitmapLCD()
{
    for (auto const& [k,v]: pixmaps_)
        XFreePixmap(dpy_, v);
}

} // wmd
