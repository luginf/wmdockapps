/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#ifndef WMDOCKAPPS_IMAGE_HH
#define WMDOCKAPPS_IMAGE_HH

#include <X11/Xlib.h>

#include <utility>
#include <unordered_map>

#include "config.hh"
#include "wmdockapps.hh"

namespace wmd {

class Image {
public:
    virtual ~Image();

    WMD_NON_COPYABLE(Image)
    WMD_NON_MOVEABLE(Image)

    [[nodiscard]] virtual Pixmap image(Theme const& theme, Color const& color) const;

    Pixmap mask = None;
    unsigned int w = 0, h = 0;

protected:
    Image(Display* dpy, XPM xpm) : dpy_(dpy), xpm_(xpm) {}

    Display* dpy_;
    XPM      xpm_;
};

class ImageColor : public Image {
public:
    ImageColor(Display* dpy, XPM xpm);
    ~ImageColor() override;

    [[nodiscard]] virtual Pixmap image(Theme const& theme, Color const& color) const override;

private:
    Pixmap pixmap;
};

class ImageLCD : public Image {
public:
    ImageLCD(Display* dpy, XPM xpm);
    ~ImageLCD() override;

    [[nodiscard]] virtual Pixmap image(Theme const& theme, Color const& color) const override;

private:
    mutable std::unordered_map<Panel, Pixmap> pixmaps_;
};

class BitmapLCD : public Image {
public:
    BitmapLCD(Display* dpy, XPM xpm);
    ~BitmapLCD() override;

    [[nodiscard]] virtual Pixmap image(Theme const& theme, Color const& color) const override;

private:
    mutable std::unordered_map<RGBColor, Pixmap> pixmaps_;
};

} // wmd

#endif //WMDOCKAPPS_IMAGE_HH
