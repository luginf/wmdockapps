/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <X11/Xlib.h>
#include <X11/X.h>

#include "wmdockapps.hh"
#include "config.hh"

namespace wmd {

struct WMDockApp::priv
{
    priv(int argc, char* argv[], std::vector<CustomArg> const& args, const char* name, const char* description);

    Display* dpy            = nullptr;
    Window   root           = None,
             app_win        = None,
             icon_win       = None;
    GC       gc             = None;
    GC       gc_mask        = None;
    Atom     delete_window  = None;
    Pixmap   buffer         = None;
    Pixmap   clip_mask      = None;
    size_t   size           = 64;

    Atom        clipboard_atom    = None;
    Atom        utf8_string_atom  = None;
    Atom        targets_atom      = None;
    std::string clipboard_text;

    char     instance_name[256] {};
    char     class_name[256] {};

    struct WidgetRect {
        std::string id;
        int x, y, w, h;
    };
    std::vector<WidgetRect> ids {}; // ids drawn in the last frame

    std::vector<std::unique_ptr<wmd::Image>> images {};
    std::vector<std::unique_ptr<wmd::Font>> fonts {};

    Font const* font_large = nullptr;
    Font const* font_medium = nullptr;
    Font const* font_medium_wide = nullptr;
    Font const* font_small = nullptr;
    Font const* font_tiny = nullptr;

    Config config;
};

struct Color::priv {
    Panel                   panel = Panel::Normal;
    LCDColor                lcd_color = LCDColor::On;
    std::optional<RGBColor> rgb_color {};
};

}

#endif //WMDOCKAPPS_WMDOCKAPP_HH
