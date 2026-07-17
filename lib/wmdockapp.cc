#include "wmdockapp_priv.hh"

#include <cstring>
#include <getopt.h>

#include <X11/Xutil.h>
#include <X11/xpm.h>
#include <X11/extensions/shape.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "xpm/font_large_digits.xpm"
#include "xpm/font_large_null.xpm"
#include "xpm/font_medium.xpm"
#include "xpm/font_lcd_medium.xpm"
#include "xpm/font_lcd_medium_null.xpm"
#pragma GCC diagnostic pop

#include "font.hh"
#include "image.hh"

using namespace std::string_literals;

namespace wmd {

Font const* WMDockApp::font_large_digits() const { return p->font_large_digits; }
Font const* WMDockApp::font_medium() const { return p->font_medium; }
Font const* WMDockApp::font_medium_lcd() const { return p->font_medium_lcd; }

WMDockApp::priv::priv(int argc, char* argv[], const char* name, const char* description)
    : config(argc, argv, name, description)
{
}

WMDockApp::WMDockApp(int argc, char** argv, std::vector<CustomArg> const& args, char const* instance_name_, const char* description)
    : p(std::make_unique<WMDockApp::priv>(argc, argv, instance_name_, description))
{
    (void) args;

#ifdef DEBUG
    strcpy(p->instance_name, "WMDdebug");
#else
    strncpy(p->instance_name, instance_name_, sizeof(p->instance_name) - 1);
    p->instance_name[sizeof(p->instance_name) - 1] = '\0';
#endif
    strcpy(p->class_name, "WMDockApp");

    // detect things
    if ((p->dpy = XOpenDisplay(p->config.display ? p->config.display->c_str() : nullptr)) == nullptr)
        throw std::runtime_error("Unable to open display "s + XDisplayName(nullptr));
    p->root = RootWindow(p->dpy, DefaultScreen(p->dpy));

    // create windows
    p->app_win = XCreateSimpleWindow(p->dpy, p->root, 1, 1, p->size, p->size, 0, 0, 0);
    p->icon_win = XCreateSimpleWindow(p->dpy, p->app_win, 0, 0, p->size, p->size, 0, 0, 0);

    // class hint
    XClassHint class_hint;
    class_hint.res_name =  p->instance_name;
    class_hint.res_class = p->class_name;
    XSetClassHint(p->dpy, p->app_win, &class_hint);

    // delete atom
    p->delete_window = XInternAtom(p->dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(p->dpy, p->app_win, &p->delete_window, 1);
    XSetWMProtocols(p->dpy, p->icon_win, &p->delete_window, 1);

    // Set windowname
    XStoreName(p->dpy, p->app_win, p->instance_name);
    XSetIconName(p->dpy, p->app_win, p->class_name);

    // set size hints
    XSizeHints size_hints;
    size_hints.x = 0;
    size_hints.y = 0;
    size_hints.min_width = (int) p->size;
    size_hints.min_height = (int) p->size;
    size_hints.max_width = (int) p->size;
    size_hints.max_height = (int) p->size;
    size_hints.base_width = (int) p->size;
    size_hints.base_height = (int) p->size;
    size_hints.flags = USPosition | PMinSize | PMaxSize | PBaseSize;
    XSetWMNormalHints(p->dpy, p->app_win, &size_hints);

    // set wmhints
    XWMHints wm_hints;
    wm_hints.initial_state = WithdrawnState;
    wm_hints.icon_window = p->icon_win;
    wm_hints.icon_x = 0;
    wm_hints.icon_y = 0;
    wm_hints.window_group = p->app_win;
    wm_hints.flags = StateHint | IconWindowHint | IconPositionHint | WindowGroupHint;
    XSetWMHints(p->dpy, p->app_win, &wm_hints);

    // Set command
    XSetCommand(p->dpy, p->app_win, argv, argc);

    // capture events
    XSelectInput(p->dpy, p->icon_win, ButtonPressMask | ExposureMask);

    // map windows
    XMapWindow(p->dpy, p->icon_win);
    XMapWindow(p->dpy, p->app_win);
    XSync(p->dpy, False);

    // create GC
    unsigned long gcm = GCGraphicsExposures;
    XGCValues gcv;
    gcv.graphics_exposures = false;
    p->gc = XCreateGC(p->dpy, p->root, gcm, &gcv);

    // buffer pixmap
    p->buffer = XCreatePixmap(p->dpy, p->root, p->size, p->size, (unsigned int) DefaultDepth(p->dpy, DefaultScreen(p->dpy)));

    // create fonts (TODO - method for creating fonts)
    p->font_large_digits = create_font(xpm_font_large_digits, xpm_font_large_null, '0', 12);
    p->font_medium = create_font(xpm_font_medium, nullptr, '0', 6);
    p->font_medium_lcd = create_font(xpm_font_lcd_medium, xpm_font_lcd_medium_null, '0', 6);
}

WMDockApp::~WMDockApp()
{
    p->bitmaps.clear();
    p->images.clear();
    p->fonts.clear();

    if (p->clip_mask != None)
        XFreePixmap(p->dpy, p->clip_mask);
    XFreePixmap(p->dpy, p->buffer);

    XCloseDisplay(p->dpy);
}

Image const* WMDockApp::create_color_image(XPM xpm)
{
    return p->images.emplace_back(new Image(p->dpy, xpm)).get();
}

Image const* WMDockApp::create_themed_image(XPM xpm)
{
    unsigned int w, h, p_, n_colors;
    sscanf(xpm[0], "%u %u %u %u", &w, &h, &n_colors, &p_);
    if (n_colors != 5) {
        fprintf(stderr, "Theme LCDs should always have 5 colors: background, off, dim, on and bright.");
        abort();
    }

    RGBColor colors[] = {
        p->config.theme().panel_normal.lcd_off,
        p->config.theme().panel_normal.lcd_dim,
        p->config.theme().panel_normal.lcd_on,
        p->config.theme().panel_normal.lcd_bright
    };

    // copy XPM
    char** new_xpm = (char **) calloc(h + n_colors + 1, sizeof(char *));
    for (size_t i = 0; i < (h + n_colors + 1); ++i) {
        if (i == 1) {
            new_xpm[i] = (char *) calloc(9, 1);
            sprintf(new_xpm[i], "%c\tc None", xpm[i][0]);
        } else if (i >= 2 && i <= 5) {
            new_xpm[i] = (char *) calloc(12, 1);
            sprintf(new_xpm[i], "%c\tc #%02X%02X%02X", xpm[i][0], colors[i-2].r, colors[i-2].g, colors[i-2].b);
        } else {
            new_xpm[i] = (char *) calloc(1, strlen(xpm[i]) + 1);
            strcpy(new_xpm[i], xpm[i]);
        }
    }

    // create image
    Image const* image = p->images.emplace_back(new Image(p->dpy, new_xpm)).get();

    // free XPM
    for (size_t i = 0; i < (h + n_colors + 1); ++i)
        free(new_xpm[i]);
    free(new_xpm);

    return image;
}

Bitmap const* WMDockApp::create_bitmap(XPM xpm_)
{
    auto bitmap = [this](XPM xpm, RGBColor const& fg) -> Image const* {

        unsigned int w, h, p_, n_colors;
        sscanf(xpm[0], "%u %u %u %u", &w, &h, &n_colors, &p_);
        if (n_colors != 2) {
            fprintf(stderr, "Bitmap LCDs should always have 2 colors: background and foreground.");
            abort();
        }

        // copy XPM
        char** new_xpm = (char **) calloc(h + n_colors + 1, sizeof(char *));
        for (size_t i = 0; i < (h + n_colors + 1); ++i) {
            if (i == 1) {
                new_xpm[i] = (char *) calloc(9, 1);
                sprintf(new_xpm[i], "%c\tc None", xpm[i][0]);
            } else if (i == 2) {
                new_xpm[i] = (char *) calloc(12, 1);
                sprintf(new_xpm[i], "%c\tc #%02X%02X%02X", xpm[i][0], fg.r, fg.g, fg.b);
            } else {
                new_xpm[i] = (char *) calloc(1, strlen(xpm[i]) + 1);
                strcpy(new_xpm[i], xpm[i]);
            }
        }

        // create image
        auto image = p->images.emplace_back(std::make_unique<Image>(p->dpy, new_xpm)).get();

        // free XPM
        for (size_t i = 0; i < (h + n_colors + 1); ++i)
            free(new_xpm[i]);
        free(new_xpm);

        return image;
    };

    return p->bitmaps.emplace_back(new Bitmap {
        bitmap(xpm_, p->config.theme().panel_normal.lcd_off),
        bitmap(xpm_, p->config.theme().panel_normal.lcd_dim),
        bitmap(xpm_, p->config.theme().panel_normal.lcd_on),
        bitmap(xpm_, p->config.theme().panel_normal.lcd_bright),
    }).get();
}

Font const* WMDockApp::create_font(XPM bitmap_xpm, XPM null_char_xpm, uint8_t char_start_, size_t char_w_)
{
    return p->fonts.emplace_back(new Font(this, bitmap_xpm, null_char_xpm, char_start_, char_w_)).get();
}

Font const* WMDockApp::create_font(XPM bitmap_xpm, uint8_t char_start_, size_t char_w_)
{
    return p->fonts.emplace_back(new Font(this, bitmap_xpm, nullptr, char_start_, char_w_)).get();
}

void WMDockApp::set_transparency_mask(XPM xpm)
{
    if (p->clip_mask != None)
        XFreePixmap(p->dpy, p->clip_mask);

    XpmAttributes attr {};
    Pixmap pixmap;
    if (XpmCreatePixmapFromData(p->dpy, p->root, xpm, &pixmap, &p->clip_mask, &attr) != XpmSuccess)
        throw std::runtime_error("Could not load XPM pixmap.");
    XShapeCombineMask(p->dpy, p->icon_win, ShapeBounding, 0, 0, p->clip_mask, ShapeSet);

}

void WMDockApp::set_transparency_panel(int x, int y, int w, int h)
{
    // create empty transparency mask
    if (p->clip_mask != None)
        XFreePixmap(p->dpy, p->clip_mask);
    p->clip_mask = XCreatePixmap(p->dpy, p->root, (unsigned) w, (unsigned) h, 1);

    XGCValues gcvt;
    gcvt.foreground = 0;   // transparent
    GC gct = XCreateGC(p->dpy, p->clip_mask, GCForeground, &gcvt);
    XFillRectangle(p->dpy, p->clip_mask, gct, 0, 0, w, h);
    XSetForeground(p->dpy, gct, 1);
    XFillRectangle(p->dpy, p->clip_mask, gct, 0, 1, (unsigned) w, (unsigned) h-1);
    XFillRectangle(p->dpy, p->clip_mask, gct, 1, 0, (unsigned) w-1, (unsigned) h);
    XShapeCombineMask(p->dpy, p->icon_win, ShapeBounding, x, y, p->clip_mask, ShapeSet);
    XFreeGC(p->dpy, gct);
}

Frame WMDockApp::next_frame(std::chrono::milliseconds max_wait)
{
    return Frame(this, max_wait);
}

std::string WMDockApp::version() { return VERSION; }

}