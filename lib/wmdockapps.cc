#include "wmdockapps.hh"

#include <cstdarg>
#include <cstring>
#include <cstdint>

#include <memory>
#include <ranges>
#include <string>
#include <stdexcept>
#include <thread>
#include <vector>
#include <unordered_set>

using namespace std::string_literals;

#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/xpm.h>
#include <X11/extensions/shape.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "xpm/font_large_digits.xpm"
#include "xpm/font_large_null.xpm"
#include "xpm/font_medium.xpm"
#pragma GCC diagnostic pop

namespace wmd {

// region Theme
//
//

struct RGBColor { uint8_t r, g, b; };

struct PanelColors {
    RGBColor bevel_dark_1;
    RGBColor bevel_dark_2;
    RGBColor bevel_dark_3;
    RGBColor bevel_dark_4;
    RGBColor bevel_light;
    RGBColor bg;
};

struct Theme {
    RGBColor lcd_off    = { 120, 128, 115 };
    RGBColor lcd_dim    = { 82, 90, 82 };
    RGBColor lcd_on     = { 33, 40, 33 };
    RGBColor lcd_bright = { 0, 0, 0 };

    PanelColors panel_normal = {
        .bevel_dark_1 = { 2, 2, 2 },
        .bevel_dark_2 = { 19, 19, 19 },
        .bevel_dark_3 = { 72, 76, 70 },
        .bevel_dark_4 = { 124, 130, 124 },
        .bevel_light  = { 222, 222, 222 },
        .bg           = { 142, 150, 138 },
    };
    PanelColors panel_backlight = {
        .bevel_dark_1 = { 2, 2, 2 },
        .bevel_dark_2 = { 19, 19, 19 },
        .bevel_dark_3 = { 110, 198, 59 },
        .bevel_dark_4 = { 110, 198, 59 },
        .bevel_light  = { 222, 222, 222 },
        .bg           = { 110, 198, 59 },
    };
    PanelColors panel_warning = {
        .bevel_dark_1 = { 2, 2, 2 },
        .bevel_dark_2 = { 19, 19, 19 },
        .bevel_dark_3 = { 255, 165, 0 },
        .bevel_dark_4 = { 255, 165, 0 },
        .bevel_light  = { 222, 222, 222 },
        .bg           = { 255, 165, 0 },
    };
    PanelColors panel_error = {
        .bevel_dark_1 = { 2, 2, 2 },
        .bevel_dark_2 = { 19, 19, 19 },
        .bevel_dark_3 = { 123, 20, 20 },
        .bevel_dark_4 = { 181, 75, 72 },
        .bevel_light  = { 222, 222, 222 },
        .bg           = { 210, 102, 97 },
    };
};

static Theme theme;

// endregion

// region WMDockApp
//
//

struct WMDockApp::priv {
    Display* dpy;
    Window   root, app_win, icon_win;
    GC       gc;
    Atom     delete_window;
    Pixmap   buffer = None;
    Pixmap   clip_mask = None;
    bool     running = true;
    size_t   size = 64;

    char     instance_name[256];
    char     class_name[256];

    std::vector<std::unique_ptr<wmd::Image>> images;
    std::vector<std::unique_ptr<wmd::Bitmap>> bitmaps;

    std::unique_ptr<wmd::Font> font_large_digits;
    std::unique_ptr<wmd::Font> font_medium;
};

WMDockApp::WMDockApp(int argc, char** argv, char const* instance_name_, char const* class_name_)
{
    strncpy(p->instance_name, instance_name_, sizeof(p->instance_name) - 1);
    p->instance_name[sizeof(p->instance_name) - 1] = '\0';
    strncpy(p->class_name, class_name_, sizeof(p->class_name) - 1);
    p->class_name[sizeof(p->class_name) - 1] = '\0';

    // detect things
    if ((p->dpy = XOpenDisplay(nullptr)) == nullptr)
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
    XSelectInput(p->dpy, p->icon_win, ButtonPressMask);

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

    // create fonts
    p->font_large_digits = std::make_unique<Font>(xpm_font_large_digits, xpm_font_large_null, '0', 12);
    p->font_medium = std::make_unique<Font>(xpm_font_medium, '0', 6);
}

WMDockApp::~WMDockApp()
{
    p->font_large_digits.reset();
    p->font_medium.reset();

    p->bitmaps.clear();
    p->images.clear();

    if (p->clip_mask != None)
        XFreePixmap(p->dpy, p->clip_mask);
    XFreePixmap(p->dpy, p->buffer);

    XCloseDisplay(p->dpy);
}

Image const& WMDockApp::create_color_image(XPM xpm)
{
    return *p->images.emplace_back(new Image(this, xpm));
}

Image const& WMDockApp::create_themed_image(XPM xpm)
{
    unsigned int w, h, p_, n_colors;
    sscanf(xpm[0], "%u %u %u %u", &w, &h, &n_colors, &p_);
    if (n_colors != 5) {
        fprintf(stderr, "Theme LCDs should always have 5 colors: background, off, dim, on and bright.");
        abort();
    }

    RGBColor colors[] = {
        theme.lcd_off,
        theme.lcd_dim,
        theme.lcd_on,
        theme.lcd_bright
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
    Image const& image = *p->images.emplace_back(new Image(this, xpm));

    // free XPM
    for (size_t i = 0; i < (h + n_colors + 1); ++i)
        free(new_xpm[i]);
    free(new_xpm);

    return image;
}

Bitmap const& WMDockApp::create_bitmap(XPM xpm_)
{
    auto bitmap = [this](XPM xpm, RGBColor const& fg) -> Image {

        unsigned int w, h, p, n_colors;
        sscanf(xpm[0], "%u %u %u %u", &w, &h, &n_colors, &p);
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
        Image image(this, new_xpm);

        // free XPM
        for (size_t i = 0; i < (h + n_colors + 1); ++i)
            free(new_xpm[i]);
        free(new_xpm);

        return image;
    };

    return *p->bitmaps.emplace_back(new Bitmap {
        bitmap(xpm_, theme.lcd_off),
        bitmap(xpm_, theme.lcd_dim),
        bitmap(xpm_, theme.lcd_on),
        bitmap(xpm_, theme.lcd_bright),
    });
}

void WMDockApp::set_transparency_mask(XPM xpm)
{
    if (p->clip_mask != None)
        XFreePixmap(p->dpy, p->clip_mask);

    XpmAttributes attr;
    Pixmap pixmap;
    if (XpmCreatePixmapFromData(p->dpy, p->root, xpm, &pixmap, &p->clip_mask, &attr) != XpmSuccess)
        throw std::runtime_error("Could not load XPM pixmap.");
    XShapeCombineMask(p->dpy, p->icon_win, ShapeBounding, 0, 0, p->clip_mask, ShapeSet);

}

void WMDockApp::set_transparency_panel(int x, int y, int w, int h)
{
    // create empty transparency mask
    p->clip_mask = XCreatePixmap(p->dpy, p->root, (unsigned) w, (unsigned) h, 1);
    XGCValues gcvt;
    gcvt.foreground = 0;   // transparent
    GC gct = XCreateGC(p->dpy, p->clip_mask, GCForeground, &gcvt);
    XSetForeground(p->dpy, gct, 1);
    XFillRectangle(p->dpy, p->clip_mask, gct, 0, 1, (unsigned) w, (unsigned) h-1);
    XFillRectangle(p->dpy, p->clip_mask, gct, 1, 0, (unsigned) w-1, (unsigned) h);
    XShapeCombineMask(p->dpy, p->icon_win, ShapeBounding, x, y, p->clip_mask, ShapeSet);
    XFreeGC(p->dpy, gct);
}

Frame WMDockApp::next_frame()
{
    return {};
}

Font const& WMDockApp::font_large_digits() const { return *p->font_large_digits; }
Font const& WMDockApp::font_medium() const { return *p->font_medium; }

// endregion

// region Frame
//
//

Frame::Frame()
{

}

Frame::operator bool() const
{
    return false;
}

void Frame::render()
{

}

bool Frame::panel(std::string const& id, int x, int y, int w, int h, Panel type)
{
    PanelColors c;
    switch (type) {
        case Panel::Normal:    c = theme.panel_normal; break;
        case Panel::Backlight: c = theme.panel_backlight; break;
        case Panel::Warning:   c = theme.panel_warning; break;
        case Panel::Error:     c = theme.panel_error; break;
        default: abort();
    }

    XSetForeground(dpy, gc, xcolor(c.bg));
    XFillRectangle(dpy, buffer, gc, x + 4, y + 4, (uint32_t) (w - 6), (uint32_t) (h - 6));

    XSetForeground(dpy, gc, xcolor(c.bevel_dark_1));
    XDrawLine(dpy, buffer, gc, x+1, y, x+w-2, y);
    XDrawLine(dpy, buffer, gc, x, y+1, x, y+h-2);
    XDrawLine(dpy, buffer, gc, x, y+h-2, x+w-3, y+h-2);
    XDrawLine(dpy, buffer, gc, x+w-2, y, x+w-2, y+h-3);
    XDrawPoint(dpy, buffer, gc, x+1, y+1);

    XSetForeground(dpy, gc, xcolor(c.bevel_dark_2));
    XDrawLine(dpy, buffer, gc, x+2, y+1, x+w-3, y+1);
    XDrawLine(dpy, buffer, gc, x+1, y+2, x+1, y+h-3);
    XDrawPoint(dpy, buffer, gc, x+2, y+2);

    XSetForeground(dpy, gc, xcolor(c.bevel_dark_3));
    XDrawLine(dpy, buffer, gc, x+3, y+2, x+w-3, y+2);
    XDrawLine(dpy, buffer, gc, x+2, y+3, x+2, y+h-3);
    XDrawPoint(dpy, buffer, gc, x+3, y+3);

    XSetForeground(dpy, gc, xcolor(c.bevel_dark_4));
    XDrawLine(dpy, buffer, gc, x+4, y+3, x+w-3, y+3);
    XDrawLine(dpy, buffer, gc, x+3, y+4, x+3, y+h-3);
    XDrawPoint(dpy, buffer, gc, x+4, y+4);

    XSetForeground(dpy, gc, xcolor(c.bevel_light));
    XDrawLine(dpy, buffer, gc, x+1, y+h-1, x+w-2, y+h-1);
    XDrawLine(dpy, buffer, gc, x+w-1, y+1, x+w-1, y+h-2);
    XDrawPoint(dpy, buffer, gc, x+w-2, y+h-2);

    if (!id.empty())
        ids.emplace_back(id, x, y, w, h);
    return !id.empty() && ids_with_events.contains(id);
}

void Frame::panel(int x, int y, int w, int h, Panel type)
{

}

bool Frame::draw(std::string const& id, Image const& image, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    return false;
}

bool
Frame::draw(std::string const& id, Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x, int src_y,
    int w, int h)
{
    return false;
}

void Frame::draw(Image const& image, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{

}

void Frame::draw(Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{

}

void Frame::text(Font const& font, LCDColor color, int pos_x, int pos_y, char const* fmt, ...)
{

}

// endregion

// region Image
//
//

struct Image::priv {
    WMDockApp const* app;
    Pixmap image = None;
    Pixmap mask  = None;
    unsigned int w = 0, h = 0;
};

Image::Image(WMDockApp const* app, XPM xpm)
    : p(std::make_unique<Image::priv>(app))
{
    auto root = RootWindow(app->p->dpy, DefaultScreen(app->p->dpy));

    XpmAttributes attr {};
    attr.valuemask = 0;
    if (XpmCreatePixmapFromData(app->p->dpy, root, xpm, &p->image, &p->mask, &attr) != XpmSuccess)
        throw std::runtime_error("Could not load XPM pixmap.");

    Window win;
    int x, y;
    unsigned int p1, p2;
    XGetGeometry(app->p->dpy, p->image, &win, &x, &y, &p->w, &p->h, &p1, &p2);
}

Image::~Image()
{
    if (p) {
        XFreePixmap(p->app->p->dpy, p->image);
        XFreePixmap(p->app->p->dpy, p->mask);
    }
}

unsigned int Image::w() const { return p->w; }
unsigned int Image::h() const { return p->h; }

// endregion

// region Fonts
//
//

Font::Font(WMDockApp* app, XPM bitmap_xpm, XPM null_char_xpm, uint8_t char_start_, size_t char_w_)
    : bitmap(app->create_bitmap(bitmap_xpm)),
      null_char(null_char_xpm ? app->create_bitmap(null_char_xpm) : bitmap),
      char_start(char_start_),
      char_w(char_w_),
      has_null_char(null_char_xpm)
{
    if (bitmap[0].w() % char_w_)
        throw std::logic_error("Bitmap width needs to be divisible by the number of characters.");
    if (has_null_char && (null_char[0].w() != char_w_ || null_char[0].h() != bitmap[0].h()))
        throw std::logic_error("Null char character size does not match.");

    char_h = bitmap[0].h();
}

Font::Font(WMDockApp* app, XPM bitmap_, uint8_t char_start_, size_t char_w_)
    : Font(app, bitmap_, nullptr, char_start_, char_w_) {}

// endregion

}