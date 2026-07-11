#include "wmdockapps.hh"

#include <cstring>
#include <cstdint>

#include <string>
#include <stdexcept>
#include <thread>

using namespace std::string_literals;

#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xproto.h>
#include <X11/xpm.h>
#include <X11/extensions/shape.h>

namespace wmd {

//
// variables
//

static Display* dpy;
static Window   root, app_win, icon_win;
static GC       gc;
static Pixmap   buffer = None;
static Pixmap   clip_mask = None;

static char     instance_name[256];
static char     class_name[256];

constexpr unsigned long SIZE = 64;

struct Color { uint8_t r, g, b; };

struct PanelColors {
    Color bevel_dark_1;
    Color bevel_dark_2;
    Color bevel_dark_3;
    Color bevel_dark_4;
    Color bevel_light;
    Color bg;
};

struct Theme {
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

struct Image::priv {
    Pixmap image      = None;
};

//
// support functions
//

static unsigned long xcolor(Color const& c)
{
    return ((uint32_t) c.r << 16) | ((uint32_t) c.g << 8) | c.b;
}

//
// initialization
//

void init(int argc, char** argv, const char* instance_name_, const char* class_name_)
{
    strncpy(instance_name, instance_name_, sizeof(instance_name));
    strncpy(class_name, class_name_, sizeof(class_name));

    // detect things
    if ((dpy = XOpenDisplay(nullptr)) == nullptr)
        throw std::runtime_error("Unable to open display "s + XDisplayName(nullptr));
    root = RootWindow(dpy, DefaultScreen(dpy));

    // create windows
    app_win = XCreateSimpleWindow(dpy, root, 1, 1, SIZE, SIZE, 0, 0, 0);
    icon_win = XCreateSimpleWindow(dpy, app_win, 0, 0, SIZE, SIZE, 0, 0, 0);

    // class hint
    XClassHint class_hint;
    class_hint.res_name =  instance_name;
    class_hint.res_class = class_name;
    XSetClassHint(dpy, app_win, &class_hint);

    // delete atom
    Atom delete_window = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(dpy, app_win, &delete_window, 1);
    XSetWMProtocols(dpy, icon_win, &delete_window, 1);

    // Set windowname
    XStoreName(dpy, app_win, instance_name);
    XSetIconName(dpy, app_win, class_name);

    // set size hints
    XSizeHints size_hints;
    size_hints.x = 0;
    size_hints.y = 0;
    size_hints.min_width = (int) SIZE;
    size_hints.min_height = (int) SIZE;
    size_hints.max_width = (int) SIZE;
    size_hints.max_height = (int) SIZE;
    size_hints.base_width = (int) SIZE;
    size_hints.base_height = (int) SIZE;
    size_hints.flags = USPosition | PMinSize | PMaxSize | PBaseSize;
    XSetWMNormalHints(dpy, app_win, &size_hints);

    // set wmhints
    XWMHints wm_hints;
    wm_hints.initial_state = WithdrawnState;
    wm_hints.icon_window = icon_win;
    wm_hints.icon_x = 0;
    wm_hints.icon_y = 0;
    wm_hints.window_group = app_win;
    wm_hints.flags = StateHint | IconWindowHint | IconPositionHint | WindowGroupHint;
    XSetWMHints(dpy, app_win, &wm_hints);

    // Set command
    XSetCommand(dpy, app_win, argv, argc);

    // map windows
    XMapWindow(dpy, icon_win);
    XMapWindow(dpy, app_win);
    XSync(dpy, False);

    // create GC
    unsigned long gcm = GCGraphicsExposures;
    XGCValues gcv;
    gcv.graphics_exposures = false;
    gc = XCreateGC(dpy, root, gcm, &gcv);

    // buffer pixmap
    buffer = XCreatePixmap(dpy, root, SIZE, SIZE, (unsigned int) DefaultDepth(dpy, DefaultScreen(dpy)));

}

void finalize()
{
    XFreePixmap(dpy, clip_mask);
    XCloseDisplay(dpy);
}

//
// immediate commands
//

void transparency_mask(char* xpm[])
{
    if (clip_mask != None)
        XFreePixmap(dpy, clip_mask);

    XpmAttributes attr;
    Pixmap pixmap;
    if (XpmCreatePixmapFromData(dpy, root, xpm, &pixmap, &clip_mask, &attr) != XpmSuccess)
        throw std::runtime_error("Could not load XPM pixmap.");
    XShapeCombineMask(dpy, icon_win, ShapeBounding, 0, 0, clip_mask, ShapeSet);
}

void transparency_panel(int x, int y, int w, int h)
{
    // create empty transparency mask
    clip_mask = XCreatePixmap(dpy, root, (unsigned) w, (unsigned) h, 1);
    XGCValues gcvt;
    gcvt.foreground = 0;   // transparent
    GC gct = XCreateGC(dpy, clip_mask, GCForeground, &gcvt);
    XSetForeground(dpy, gct, 1);
    XFillRectangle(dpy, clip_mask, gct, 0, 1, w, h-1);
    XFillRectangle(dpy, clip_mask, gct, 1, 0, w-1, h);
    XShapeCombineMask(dpy, icon_win, ShapeBounding, x, y, clip_mask, ShapeSet);
    XFreeGC(dpy, gct);
}

bool running()
{
    return true;
}

void wait_events(size_t max_wait_ms)
{
    XEvent e;
    bool has_events = XPending(dpy);
    if (has_events) {
        while (XPending(dpy)) {
            XNextEvent(dpy, &e);

            switch (e.type) {

            }
        }

    } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(max_wait_ms));
    }
}

void new_frame()
{
}

bool panel(int x, int y, int w, int h, Panel type)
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

    return false;
}

void render()
{
    XCopyArea(dpy, buffer, icon_win, gc, 0, 0, SIZE, SIZE, 0, 0);
    XFlush(dpy);
}

void draw(Image const& image, int pos_x, int pos_y)
{
    XCopyArea(dpy, image.p->image, buffer, gc, 0, 0, SIZE, SIZE, pos_x, pos_y);
}

//
// IMAGE
//

Image::Image(char** xpm)
    : p(std::make_unique<Image::priv>())
{
    XpmAttributes attr;
    if (XpmCreatePixmapFromData(dpy, root, xpm, &p->image, nullptr, &attr) != XpmSuccess)
        throw std::runtime_error("Could not load XPM pixmap.");

    // XSetWindowBackgroundPixmap(dpy, icon_win, bg_image);

}

Image::~Image()
{
    XFreePixmap(dpy, p->image);
}

}