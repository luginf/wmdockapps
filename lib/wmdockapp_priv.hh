#ifndef WMDOCKAPPS_WMDOCKAPP_HH
#define WMDOCKAPPS_WMDOCKAPP_HH

#include <X11/Xlib.h>
#include <X11/X.h>

#include "wmdockapps.hh"
#include "config.hh"

namespace wmd {

struct WMDockApp::priv
{
    priv(int argc, char* argv[], const char* name, const char* description);

    Display* dpy            = nullptr;
    Window   root           = None,
             app_win        = None,
             icon_win       = None;
    GC       gc             = None;
    Atom     delete_window  = None;
    Pixmap   buffer         = None;
    Pixmap   clip_mask      = None;
    size_t   size           = 64;

    char     instance_name[256] {};
    char     class_name[256] {};

    struct WidgetRect {
        std::string id;
        int x, y, w, h;
    };
    std::vector<WidgetRect> ids {}; // ids drawn in the last frame

    std::vector<std::unique_ptr<wmd::Image>> images {};
    std::vector<std::unique_ptr<wmd::Bitmap>> bitmaps {};
    std::vector<std::unique_ptr<wmd::Font>> fonts {};

    wmd::Font const* font_large_digits = nullptr;
    wmd::Font const* font_medium = nullptr;
    wmd::Font const* font_medium_lcd = nullptr;

    Config config;
};

}

#endif //WMDOCKAPPS_WMDOCKAPP_HH
