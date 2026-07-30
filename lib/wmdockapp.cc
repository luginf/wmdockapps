/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#include "wmdockapp_priv.hh"

#include <cstring>

#include <X11/Xutil.h>
#include <X11/extensions/shape.h>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "xpm/font_large.xpm"
#include "xpm/font_medium.xpm"
#include "xpm/font_medium_wide.xpm"
#include "xpm/font_small.xpm"
#include "xpm/font_tiny.xpm"
#pragma GCC diagnostic pop

#include "font.hh"
#include "image.hh"
#include "wmdockapps.hh"

using namespace std::string_literals;

namespace wmd {

Font const* WMDockApp::font_large() const { return p->font_large; }
Font const* WMDockApp::font_medium() const { return p->font_medium; }
Font const* WMDockApp::font_medium_wide() const { return p->font_medium_wide; }
Font const* WMDockApp::font_small() const { return p->font_small; }
Font const* WMDockApp::font_tiny() const { return p->font_tiny; }

WMDockApp::priv::priv(int argc, char* argv[], std::vector<CustomArg> const& args, const char* name, const char* description)
    : config(argc, argv, args, name, description)
{
}

WMDockApp::WMDockApp(int argc, char** argv, std::vector<CustomArg> const& args, char const* instance_name_, const char* description)
    : p(std::make_unique<WMDockApp::priv>(argc, argv, args, instance_name_, description))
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

    /*
    // activate debugging
    XSynchronize(p->dpy, True);
    XSetErrorHandler([](Display* d, XErrorEvent* e) -> int {
        char buf[256];
        XGetErrorText(d, e->error_code, buf, sizeof(buf));
        fprintf(stderr, "X error: %s, resource=0x%lx, opcode=%d\n",
            buf, e->resourceid, e->request_code);
        abort();  // get a core/backtrace at the exact call site
        return 0;
    });
    */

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

    // clipboard atoms
    p->clipboard_atom = XInternAtom(p->dpy, "CLIPBOARD", False);
    p->utf8_string_atom = XInternAtom(p->dpy, "UTF8_STRING", False);
    p->targets_atom = XInternAtom(p->dpy, "TARGETS", False);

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
    wm_hints.input = True; // ask the window manager to give this dock app keyboard focus on click
    wm_hints.flags = StateHint | IconWindowHint | IconPositionHint | WindowGroupHint | InputHint;
    XSetWMHints(p->dpy, p->app_win, &wm_hints);

    // Set command
    XSetCommand(p->dpy, p->app_win, argv, argc);

    // capture events (KeyPress is also selected on app_win since focus lands there;
    // Frame's event loop explicitly re-focuses app_win on every click as a fallback
    // for window managers that don't grant click-to-focus to dock apps)
    XSelectInput(p->dpy, p->icon_win, ButtonPressMask | ExposureMask | KeyPressMask);
    XSelectInput(p->dpy, p->app_win, KeyPressMask);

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

    // transparency mask
    if (p->clip_mask != None)
        XFreePixmap(p->dpy, p->clip_mask);
    p->clip_mask = XCreatePixmap(p->dpy, p->root, (unsigned) p->size, (unsigned) p->size, 1);
    XGCValues gcvt;
    gcvt.foreground = 0;   // transparent
    p->gc_mask = XCreateGC(p->dpy, p->clip_mask, GCForeground, &gcvt);

    // create fonts
    p->font_large = create_font(xpm_font_large, 12, {
        { .first_ch = 0, .last_ch = 0, .x = 0, .y = 0 },
        { .first_ch = '0', .last_ch = '9', .x = 12, .y = 0 },
        { .first_ch = 'A', .last_ch = 'Z', .x = 132, .y = 0 },
    }, FontImageType::LCD);
    p->font_medium_wide = create_font(xpm_font_medium_wide, 7, {
        { .first_ch = 0, .last_ch = 0, .x = 0, .y = 0 },
        { .first_ch = '0', .last_ch = '9', .x = 7, .y = 0 },
        { .first_ch = 'A', .last_ch = 'Z', .x = 77, .y = 0 },
    }, FontImageType::LCD);
    p->font_medium = create_font(xpm_font_medium, 6, {
        { .first_ch = 0, .last_ch = 0, .x = 0, .y = 0 },
        { .first_ch = '0', .last_ch = '9', .x = 6, .y = 0 },
        { .first_ch = 'A', .last_ch = 'Z', .x = 66, .y = 0 },
        { .first_ch = '.', .last_ch = '.', .x = 222, .y = 0 },
    }, FontImageType::LCD);
    p->font_small = create_font(xpm_font_small, 5, {
        { .first_ch = '0', .last_ch = '9', .x = 0, .y = 0 },
        { .first_ch = 'A', .last_ch = 'Z', .x = 50, .y = 0 },
        { .first_ch = '(', .last_ch = '(', .x = 180, .y = 0 },
        { .first_ch = ')', .last_ch = ')', .x = 185, .y = 0 },
        { .first_ch = '/', .last_ch = '/', .x = 190, .y = 0 },
    }, FontImageType::Bitmap);
    p->font_tiny = create_font(xpm_font_tiny, 4, {
        { .first_ch = '!', .last_ch = '}', .x = 0, .y = 0 },
    }, FontImageType::Bitmap);
}

WMDockApp::~WMDockApp()
{
    p->images.clear();
    p->fonts.clear();

    XFreeGC(p->dpy, p->gc);
    XFreeGC(p->dpy, p->gc_mask);

    XFreePixmap(p->dpy, p->clip_mask);
    XFreePixmap(p->dpy, p->buffer);

    XCloseDisplay(p->dpy);
}

Image const* WMDockApp::create_color_image(XPM xpm)
{
    return p->images.emplace_back(new ImageColor(p->dpy, xpm)).get();
}

Image const* WMDockApp::create_lcd_image(XPM xpm)
{
    return p->images.emplace_back(new ImageLCD(p->dpy, xpm)).get();
}

Image const* WMDockApp::create_lcd_bitmap(XPM xpm)
{
    return p->images.emplace_back(std::make_unique<BitmapLCD>(p->dpy, xpm)).get();
}

Font const* WMDockApp::create_font(XPM image_xpm, size_t char_w, std::vector<CharSequence> const& char_seqs, FontImageType type)
{
    return p->fonts.emplace_back(new Font(this, image_xpm, char_w, char_seqs, type)).get();
}

void WMDockApp::draw_panel_to_mask(int x, int y, int w, int h)
{
    XSetForeground(p->dpy, p->gc_mask, 1);
    XFillRectangle(p->dpy, p->clip_mask, p->gc_mask, x, y+1, (unsigned) w, (unsigned) h-2);
    XFillRectangle(p->dpy, p->clip_mask, p->gc_mask, x+1, y, (unsigned) w-2, (unsigned) h);
    XShapeCombineMask(p->dpy, p->icon_win, ShapeBounding, 0, 0, p->clip_mask, ShapeSet);
}

void WMDockApp::draw_image_to_mask(Image const* image, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    XCopyArea(p->dpy, image->mask, p->clip_mask, p->gc_mask, src_x, src_y, w ? w : image->w - src_x, h ? h : image->h - src_y, pos_x, pos_y);
    XShapeCombineMask(p->dpy, p->icon_win, ShapeBounding, 0, 0, p->clip_mask, ShapeSet);
}

void WMDockApp::draw_rectangle_to_mask(int x, int y, int w, int h)
{
    XSetForeground(p->dpy, p->gc_mask, 1);
    XFillRectangle(p->dpy, p->clip_mask, p->gc_mask, x, y, (unsigned) w, (unsigned) h);
    XShapeCombineMask(p->dpy, p->icon_win, ShapeBounding, 0, 0, p->clip_mask, ShapeSet);
}

void WMDockApp::set_clipboard(std::string const& text)
{
    p->clipboard_text = text;
    XSetSelectionOwner(p->dpy, p->clipboard_atom, p->app_win, CurrentTime);
}

Frame WMDockApp::next_frame(std::chrono::milliseconds max_wait)
{
    return Frame(this, max_wait);
}

bool WMDockApp::option_b(std::string const& long_opt) const
{
    return p->config.custom_options().find(long_opt) != p->config.custom_options().end();
}

std::optional<int> WMDockApp::option_i(std::string const& long_opt) const
{
    try {
        return std::get<int>(p->config.custom_options().at(long_opt));
    } catch (std::exception&) {
        return {};
    }
}

std::optional<double> WMDockApp::option_d(std::string const& long_opt) const
{
    try {
        return std::get<double>(p->config.custom_options().at(long_opt));
    } catch (std::exception&) {
        return {};
    }
}

std::optional<std::string> WMDockApp::option_s(std::string const& long_opt) const
{
    try {
        return std::get<std::string>(p->config.custom_options().at(long_opt));
    } catch (std::exception&) {
        return {};
    }
}

std::string WMDockApp::version() { return VERSION; }

//
// COLOR
//

Color::Color(Panel panel_, LCDColor lcd_color_)
    : p(std::make_unique<Color::priv>(panel_, lcd_color_))
{
}

Color::Color(uint8_t r, uint8_t g, uint8_t b)
    : p(std::make_unique<Color::priv>(Panel::Normal, LCDColor::On, RGBColor(r, g, b)))
{
}

Color::Color(RGBColor const& color)
    : p(std::make_unique<Color::priv>(Panel::Normal, LCDColor::On, color))
{
}

Color::Color(LCDColor lcd_color_)
    : p(std::make_unique<Color::priv>(Panel::Normal, lcd_color_))
{
}

Color::Color(Color const& other)
{
    p = std::make_unique<Color::priv>(other.p->panel, other.p->lcd_color, other.p->rgb_color);
}

Color& Color::operator=(Color const& other)
{
    p = std::make_unique<Color::priv>(other.p->panel, other.p->lcd_color, other.p->rgb_color);
    return *this;
}

Color::~Color() = default;

}