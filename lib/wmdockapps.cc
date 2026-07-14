/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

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
#include <poll.h>
#include <getopt.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "xpm/font_large_digits.xpm"
#include "xpm/font_large_null.xpm"
#include "xpm/font_medium.xpm"
#include "xpm/font_lcd_medium.xpm"
#include "xpm/font_lcd_medium_null.xpm"
#pragma GCC diagnostic pop

namespace wmd {

struct RGBColor { uint8_t r, g, b; };

// region Support functions
//
//

static unsigned long xcolor(RGBColor const& c)
{
    return ((uint32_t) c.r << 16) | ((uint32_t) c.g << 8) | c.b;
}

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
    RGBColor lcd_off    = { 122, 130, 117 };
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

// region Image class
//
//

struct Image {
    Image(class WMDockApp const* app, XPM xpm);
    ~Image();

    Image(Image&& o) noexcept
        : app(o.app), image(std::exchange(o.image, None)),
          mask(std::exchange(o.mask, None)), w(o.w), h(o.h) {}

    Image& operator=(Image&& o) noexcept
    {
        app = o.app;
        image = std::exchange(o.image, None);
        mask = std::exchange(o.mask, None);
        w = o.w;
        h = o.h;
        return *this;
    }

WMD_NON_COPYABLE(Image)

    WMDockApp const* app;
    Pixmap image = None;
    Pixmap mask  = None;
    unsigned int w = 0, h = 0;
};

struct Bitmap {
    Image off, dim, on, bright;
};

// endregion

// region Fonts
//
//

struct Font {

    Font(class WMDockApp* app, XPM image_xpm, XPM null_char_xpm, uint8_t char_start_, size_t char_w_)
        :image(app->create_themed_image(image_xpm)),
         null_char(null_char_xpm ? app->create_themed_image(null_char_xpm) : image),
         char_start(char_start_),
         char_w(char_w_),
         has_null_char(null_char_xpm)
    {
        if (image.w % char_w_)
            throw std::logic_error("Bitmap width needs to be divisible by the number of characters.");
        if (has_null_char && (null_char.w != char_w_ || null_char.h != image.h))
            throw std::logic_error("Null char character size does not match.");

        char_h = image.h;
    }

    Image const&  image;
    Image const&  null_char;
    uint8_t       char_start;
    size_t        char_w, char_h;
    bool          has_null_char;
};

// endregion

// region WMDockApp
//
//

struct WMOpts {
    std::optional<std::string> display;
};

struct WMDockApp::priv {
    Display* dpy;
    Window   root, app_win, icon_win;
    GC       gc = None;
    Atom     delete_window = None;
    Pixmap   buffer = None;
    Pixmap   clip_mask = None;
    size_t   size = 64;

    char     instance_name[256];
    char     class_name[256];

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

    WMOpts check_arguments(int argc, char** argv, const char* name, const char* description);
};

Font const& WMDockApp::font_large_digits() const { return *p->font_large_digits; }
Font const& WMDockApp::font_medium() const { return *p->font_medium; }
Font const& WMDockApp::font_medium_lcd() const { return *p->font_medium_lcd; }

WMDockApp::WMDockApp(int argc, char** argv, char const* instance_name_, char const* class_name_, const char* description)
    : p(std::make_unique<WMDockApp::priv>())
{
    auto opts = p->check_arguments(argc, argv, instance_name_, description);

    strncpy(p->instance_name, instance_name_, sizeof(p->instance_name) - 1);
    p->instance_name[sizeof(p->instance_name) - 1] = '\0';
    strncpy(p->class_name, class_name_, sizeof(p->class_name) - 1);
    p->class_name[sizeof(p->class_name) - 1] = '\0';

    // detect things
    if ((p->dpy = XOpenDisplay(opts.display ? opts.display->c_str() : nullptr)) == nullptr)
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
    p->font_large_digits = &create_font(xpm_font_large_digits, xpm_font_large_null, '0', 12);
    p->font_medium = &create_font(xpm_font_medium, nullptr, '0', 6);
    p->font_medium_lcd = &create_font(xpm_font_lcd_medium, xpm_font_lcd_medium_null, '0', 6);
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

WMOpts WMDockApp::priv::check_arguments(int argc, char** argv, const char* name, const char* description)
{
    WMOpts opts;

    auto print_help = [name, description]() {
        printf("%s: ", name);
        if (description)
            printf("%s\n", description);
        else
            printf("a WindowMaker dock application.\n");
        printf("  -d,  --display <string>      display to use\n");
        printf("  -h,  --help                  print this help\n");
    };

    while (1) {
        static struct option long_options[] = {
            {"display", required_argument, 0,  0 },
            {"help",    no_argument,       0,  0 },
            {0,         0,                 0,  0 }
        };

        int idx;
        int c = getopt_long(argc, argv, "d:vh", long_options, &idx);
        if (c == -1)
            break;

        switch (c) {
            case 'h':
                print_help();
                exit(EXIT_SUCCESS);
            case 'd':
                opts.display = optarg;
                break;
            case '?':
                print_help();
                exit(EXIT_FAILURE);
            default:
                abort();
        }
    }

    return opts;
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
    Image const& image = *p->images.emplace_back(new Image(this, new_xpm));

    // free XPM
    for (size_t i = 0; i < (h + n_colors + 1); ++i)
        free(new_xpm[i]);
    free(new_xpm);

    return image;
}

Bitmap const& WMDockApp::create_bitmap(XPM xpm_)
{
    auto bitmap = [this](XPM xpm, RGBColor const& fg) -> Image {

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

Font const& WMDockApp::create_font(XPM bitmap_xpm, XPM null_char_xpm, uint8_t char_start_, size_t char_w_)
{
    return *p->fonts.emplace_back(new Font(this, bitmap_xpm, null_char_xpm, char_start_, char_w_));
}

Font const& WMDockApp::create_font(XPM bitmap_xpm, uint8_t char_start_, size_t char_w_)
{
    return *p->fonts.emplace_back(new Font(this, bitmap_xpm, nullptr, char_start_, char_w_));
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

// endregion

// region Frame
//
//

struct Frame::priv {
    WMDockApp*                      app;
    bool                            running = true;
    std::unordered_set<std::string> ids_with_events;    // list of ids that had some event

    bool add_id(std::string const& id, int x, int y, int w, int h) const;
};

Frame::Frame(class WMDockApp* app, std::chrono::milliseconds max_wait)
    : p(std::make_unique<Frame::priv>(app))
{
    auto dpy = p->app->p->dpy;
    auto& ids = p->app->p->ids;

    p->ids_with_events.clear();

    // block for `max_wait` if there are no new events
    XEvent e;
    if (XPending(dpy) == 0) {
        struct pollfd pfd { .fd = ConnectionNumber(dpy), .events = POLLIN, .revents = 0 };
        poll(&pfd, 1, static_cast<int>(max_wait.count()));
    }

    while (XPending(dpy)) {
        XNextEvent(dpy, &e);

        switch (e.type) {
            case ButtonPress:
                if (e.xbutton.button == Button1) {
                    for (auto const& w : std::ranges::reverse_view(ids)) {
                        if (e.xbutton.x >= w.x && e.xbutton.x < w.x + w.w && e.xbutton.y >= w.y && e.xbutton.y < w.y + w.h) {
                            p->ids_with_events.emplace(w.id);
                            break;
                        }
                    }
                }
                break;
            case Expose:
                render();
                break;
            case ClientMessage:
                if ((Atom) e.xclient.data.l[0] == p->app->p->delete_window)
                    p->running = false;
                break;
            default: break;
        }
    }

    ids.clear();
}

Frame::~Frame() = default;

Frame::operator bool() const
{
    return p->running;
}

void Frame::render()
{
    auto X = p->app->p.get();
    XCopyArea(X->dpy, X->buffer, X->icon_win, X->gc, 0, 0, X->size, X->size, 0, 0);
    XFlush(X->dpy);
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

    auto dpy = p->app->p->dpy;
    auto gc = p->app->p->gc;
    auto buffer = p->app->p->buffer;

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

    return p->add_id(id, x, y, w, h);
}

void Frame::panel(int x, int y, int w, int h, Panel type)
{
    (void) panel("", x, y, w, h, type);
}

bool Frame::draw(std::string const& id, Image const& image, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    auto dpy = p->app->p->dpy;
    auto gc = p->app->p->gc;
    auto buffer = p->app->p->buffer;

    if (image.mask != None) {
        XSetClipMask(dpy, gc, image.mask);
        XSetClipOrigin(dpy, gc, pos_x - src_x, pos_y - src_y);
    }
    XCopyArea(dpy, image.image, buffer, gc, src_x, src_y, w ? w : (image.w - src_x), h ? h : (image.h - src_y), pos_x, pos_y);
    XSetClipMask(dpy, gc, None);

    return p->add_id(id, pos_x, pos_y, (image.w - src_x), h ? h : (image.h - src_y));
}

bool
Frame::draw(std::string const& id, Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x, int src_y,
    int w, int h)
{
    switch (color) {
        case LCDColor::Off:     return draw(id, bitmap.off, pos_x, pos_y, src_x, src_y, w, h);
        case LCDColor::Dim:     return draw(id, bitmap.dim, pos_x, pos_y, src_x, src_y, w, h);
        case LCDColor::On:      return draw(id, bitmap.on, pos_x, pos_y, src_x, src_y, w, h);
        case LCDColor::Bright:  return draw(id, bitmap.bright, pos_x, pos_y, src_x, src_y, w, h);
        default:
            abort();
    }
}

void Frame::draw(Image const& image, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    (void) draw("", image, pos_x, pos_y, src_x, src_y, w, h);
}

void Frame::draw(Bitmap const& bitmap, LCDColor color, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    (void) draw("", bitmap, color, pos_x, pos_y, src_x, src_y, w, h);
}

void Frame::text(Font const& font, int pos_x, int pos_y, std::string const& text)
{
    // draw chars
    const char* c = text.data();
    while (*c) {
        if (font.has_null_char)
            draw(font.null_char, pos_x, pos_y);

        size_t char_x = ((size_t) *c - font.char_start) * font.char_w;
        if (char_x < font.image.w)
            draw(font.image, pos_x, pos_y, char_x, 0, font.char_w, font.char_h);
        pos_x += (int) font.char_w;
        ++c;
    }
}

void Frame::text(Font const& font, int pos_x, int pos_y, const char* fmt, ...)
{
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int sz = vsnprintf(nullptr, 0, fmt, ap);
    char* buf = (char *) calloc(sz + 1, 1);
    vsnprintf(buf, sz+1, fmt, ap2);
    va_end(ap2);
    va_end(ap);
    text(font, pos_x, pos_y, std::string(buf));
    free(buf);
}

bool Frame::priv::add_id(std::string const& id, int x, int y, int w, int h) const {
    if (!id.empty())
        app->p->ids.emplace_back(id, x, y, w, h);
    return !id.empty() && ids_with_events.contains(id);
}

// endregion

// region Image
//
//

Image::Image(WMDockApp const* app_, XPM xpm)
    : app(app_)
{
    auto root = RootWindow(app->p->dpy, DefaultScreen(app->p->dpy));

    XpmAttributes attr {};
    attr.valuemask = 0;
    if (XpmCreatePixmapFromData(app->p->dpy, root, xpm, &image, &mask, &attr) != XpmSuccess)
        throw std::runtime_error("Could not load XPM pixmap.");

    Window win;
    int x, y;
    unsigned int p1, p2;
    XGetGeometry(app->p->dpy, image, &win, &x, &y, &w, &h, &p1, &p2);
}

Image::~Image()
{
    XFreePixmap(app->p->dpy, image);
    XFreePixmap(app->p->dpy, mask);
}

// endregion

}