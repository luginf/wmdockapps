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

// region Variables
//
//

struct RGBColor { uint8_t r, g, b; };

static Display* dpy;
static Window   root, app_win, icon_win;
static GC       gc;
static Atom     delete_window;
static Pixmap   buffer = None;
static Pixmap   clip_mask = None;
static bool     running_ = true;

static char     instance_name[256];
static char     class_name[256];

struct WidgetRect {
    std::string id;
    int x, y, w, h;
};
static std::vector<WidgetRect> ids;
static std::unordered_set<std::string> ids_with_events;

constexpr unsigned long SIZE = 64;

struct Image::priv {
    Pixmap image = None;
    Pixmap mask  = None;
};

// endregion

// region Theme
//
//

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

// region Support functions
//
//

static unsigned long xcolor(RGBColor const& c)
{
    return ((uint32_t) c.r << 16) | ((uint32_t) c.g << 8) | c.b;
}

// endregion

// region Initialization / Finalization
//
//

void init(int argc, char** argv, const char* instance_name_, const char* class_name_)
{
    strncpy(instance_name, instance_name_, sizeof(instance_name) - 1);
    instance_name[sizeof(instance_name) - 1] = '\0';
    strncpy(class_name, class_name_, sizeof(class_name) - 1);
    class_name[sizeof(class_name) - 1] = '\0';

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
    delete_window = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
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

    // capture events
    XSelectInput(dpy, icon_win, ButtonPressMask);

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

// endregion

// region Main loop
//
//

bool running()
{
    return running_;
}

void do_events(size_t max_wait_ms)
{
    ids_with_events.clear();

    XEvent e;
    bool has_events = XPending(dpy);
    if (has_events) {
        while (XPending(dpy)) {
            XNextEvent(dpy, &e);

            switch (e.type) {
                case ButtonPress:
                    if (e.xbutton.button == Button1) {
                        for (auto const& w : std::ranges::reverse_view(ids)) {
                            if (e.xbutton.x >= w.x && e.xbutton.x < w.x + w.w && e.xbutton.y >= w.y && e.xbutton.y < w.y + w.h) {
                                ids_with_events.emplace(w.id);
                                break;
                            }
                        }
                    }
                    break;
                case ClientMessage:
                    if ((Atom) e.xclient.data.l[0] == delete_window)
                        running_ = false;
                    break;
                default: break;
            }
        }

    } else {
        std::this_thread::sleep_for(std::chrono::milliseconds(max_wait_ms));
    }
}

void new_frame()
{
    ids.clear();
}

void render()
{
    XCopyArea(dpy, buffer, icon_win, gc, 0, 0, SIZE, SIZE, 0, 0);
    XFlush(dpy);
}

// endregion

// region Immediate commands
//
//

void transparency_mask(XPM xpm)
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
    XFillRectangle(dpy, clip_mask, gct, 0, 1, (unsigned) w, (unsigned) h-1);
    XFillRectangle(dpy, clip_mask, gct, 1, 0, (unsigned) w-1, (unsigned) h);
    XShapeCombineMask(dpy, icon_win, ShapeBounding, x, y, clip_mask, ShapeSet);
    XFreeGC(dpy, gct);
}

bool panel(std::string const& id, int x, int y, int w, int h, Panel type)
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

void panel(int x, int y, int w, int h, Panel type)
{
    panel("", x, y, w, h, type);
}

bool draw(std::string const& id, Image const& image, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    if (image.p->mask != None) {
        XSetClipMask(dpy, gc, image.p->mask);
        XSetClipOrigin(dpy, gc, pos_x - src_x, pos_y - src_y);
    }
    XCopyArea(dpy, image.p->image, buffer, gc, src_x, src_y, w ? (unsigned) w : (image.w() - src_x), h ? (unsigned) h : (image.h() - src_y), pos_x, pos_y);
    XSetClipMask(dpy, gc, None);

    if (!id.empty())
        ids.emplace_back(id, pos_x, pos_y, image.w(), image.h());
    return !id.empty() && ids_with_events.contains(id);
}

bool draw(std::string const& id, Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    switch (color) {
        case LCDColor::Off:     return draw(id, bitmap[0], pos_x, pos_y, src_x, src_y, w, h); break;
        case LCDColor::Dim:     return draw(id, bitmap[1], pos_x, pos_y, src_x, src_y, w, h); break;
        case LCDColor::On:      return draw(id, bitmap[2], pos_x, pos_y, src_x, src_y, w, h); break;
        case LCDColor::Bright:  return draw(id, bitmap[3], pos_x, pos_y, src_x, src_y, w, h); break;
        default:
            abort();
    }
}

void text(Font const& font, LCDColor color, int pos_x, int pos_y, const char* fmt, ...)
{
    // build string
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    char* buf = (char *) malloc((size_t) vsnprintf(nullptr, 0, fmt, ap) + 1);
    va_end(ap);

    vsprintf(buf, fmt, ap2);
    va_end(ap2);

    // draw chars
    const char* c = buf;
    while (*c) {
        if (font.null_char)
            draw(*font.null_char, LCDColor::Off, pos_x, pos_y);

        size_t char_x = ((size_t) *c - font.char_start) * font.char_w;
        if (char_x < font.bitmap[0].w())
            draw(font.bitmap, color, pos_x, pos_y, char_x, 0, font.char_w, font.char_h);
        pos_x += (int) font.char_w;
        ++c;
    }

    free(buf);
}

// endregion

// region Image
//
//

Image::Image(XPM xpm)
    : p(std::make_unique<Image::priv>())
{
    XpmAttributes attr {};
    attr.valuemask = 0;
    if (XpmCreatePixmapFromData(dpy, root, xpm, &p->image, &p->mask, &attr) != XpmSuccess)
        throw std::runtime_error("Could not load XPM pixmap.");

    Window win;
    int x, y;
    unsigned int p1, p2;
    XGetGeometry(dpy, p->image, &win, &x, &y, &w_, &h_, &p1, &p2);
}

Image::Image(Image&&) noexcept = default;
Image& Image::operator=(Image&&) noexcept = default;

Image::~Image()
{
    if (p) {
        XFreePixmap(dpy, p->image);
        XFreePixmap(dpy, p->mask);
    }
}

Image Image::color_image(XPM xpm)
{
    return Image(xpm);
}

Image Image::themed_lcd_image(XPM xpm)
{
    unsigned int w, h, p, n_colors;
    sscanf(xpm[0], "%u %u %u %u", &w, &h, &n_colors, &p);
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
    Image image(new_xpm);

    // free XPM
    for (size_t i = 0; i < (h + n_colors + 1); ++i)
        free(new_xpm[i]);
    free(new_xpm);

    return image;
}

Bitmap Image::themed_bitmap(XPM xpm_)
{
    auto bitmap = [](XPM xpm, RGBColor const& fg) -> Image {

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
        Image image(new_xpm);

        // free XPM
        for (size_t i = 0; i < (h + n_colors + 1); ++i)
            free(new_xpm[i]);
        free(new_xpm);

        return image;
    };

    return {
        bitmap(xpm_, theme.lcd_off),
        bitmap(xpm_, theme.lcd_dim),
        bitmap(xpm_, theme.lcd_on),
        bitmap(xpm_, theme.lcd_bright),
    };
}

// endregion

// region Fonts
//
//

Font::Font(XPM bitmap_, XPM null_char_, uint8_t char_start_, size_t char_w_)
    : bitmap(Image::themed_bitmap(bitmap_)),
      char_start(char_start_),
      char_w(char_w_)
{
    if (null_char_)
        null_char = std::make_unique<Bitmap>(Image::themed_bitmap(null_char_));

    if (bitmap[0].w() % char_w_)
        throw std::logic_error("Bitmap width needs to be divisible by the number of characters");
    char_end = (uint8_t) (bitmap[0].w() / char_w_);
    char_h = bitmap[0].h();
}

namespace font {

Font const& large_digits()
{
    static wmd::Font f(font_large_digits, font_large_null, '0', 12);
    return f;
}

Font const& medium()
{
    static wmd::Font f(font_medium, '0', 6);
    return f;
}

}

// endregion

}