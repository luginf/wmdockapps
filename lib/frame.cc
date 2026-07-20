/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#include "frame_priv.hh"

#include <cstdarg>

#include <poll.h>

#include "font.hh"
#include "image.hh"
#include "wmdockapp_priv.hh"
#include "wmdockapps.hh"


namespace wmd {

static unsigned long xcolor(RGBColor const& c)
{
    return ((uint32_t) c.r << 16) | ((uint32_t) c.g << 8) | c.b;
}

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
                    for (auto w = ids.rbegin(); w != ids.rend(); ++w) {
                        if (e.xbutton.x >= w->x && e.xbutton.x < w->x + w->w && e.xbutton.y >= w->y && e.xbutton.y < w->y + w->h) {
                            p->ids_with_events.emplace(w->id);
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
    Theme const& theme = p->app->p->config.theme();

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

    XSetForeground(dpy, gc, xcolor(c.bevel_dark));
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

bool Frame::draw(std::string const& id, Image const* image, Panel panel, LCDColor color, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    auto dpy = p->app->p->dpy;
    auto gc = p->app->p->gc;
    auto buffer = p->app->p->buffer;

    if (image->mask != None) {
        XSetClipMask(dpy, gc, image->mask);
        XSetClipOrigin(dpy, gc, pos_x - src_x, pos_y - src_y);
    }

    Pixmap src = image->image(p->app->p->config.theme(), panel, color);
    XCopyArea(dpy, src, buffer, gc, src_x, src_y, w ? w : (image->w - src_x), h ? h : (image->h - src_y), pos_x, pos_y);
    XSetClipMask(dpy, gc, None);

    return p->add_id(id, pos_x, pos_y, (image->w - src_x), h ? h : (image->h - src_y));
}

bool Frame::draw(std::string const& id, Image const* image, Panel panel, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    return draw(id, image, panel, LCDColor::On, pos_x, pos_y, src_x, src_y, w, h);
}

bool Frame::draw(std::string const& id, Image const* image, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    return draw(id, image, Panel::Normal, LCDColor::On, pos_x, pos_y, src_x, src_y, w, h);
}

void Frame::draw(Image const* image, Panel panel, LCDColor color, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    (void) draw("", image, panel, color, pos_x, pos_y, src_x, src_y, w, h);
}

void Frame::draw(Image const* image, Panel panel, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    (void) draw("", image, panel, pos_x, pos_y, src_x, src_y, w, h);
}

void Frame::draw(Image const* image, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    (void) draw("", image, pos_x, pos_y, src_x, src_y, w, h);
}

void Frame::text(Font const* font, Panel panel, LCDColor color, int pos_x, int pos_y, std::string const& text)
{
    // draw chars
    const char* c = text.data();
    while (*c) {
        auto cp = font->char_pos(*c);

        if (cp.null_x)
            draw(font->image, panel, color, pos_x, pos_y, *cp.null_x, *cp.null_y, cp.w, cp.h);

        if (cp.x)
            draw(font->image, panel, color, pos_x, pos_y, *cp.x, *cp.y, cp.w, cp.h);

        pos_x += (int) cp.w;
        ++c;
    }
}

void Frame::text(Font const* font, Panel panel, int pos_x, int pos_y, const char* fmt, ...)
{
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int sz = vsnprintf(nullptr, 0, fmt, ap);
    char* buf = (char *) calloc(sz + 1, 1);
    vsnprintf(buf, sz+1, fmt, ap2);
    va_end(ap2);
    va_end(ap);
    text(font, panel, pos_x, pos_y, std::string(buf));
    free(buf);
}

void Frame::text(Font const* font, int pos_x, int pos_y, std::string const& text)
{
    this->text(font, Panel::Normal, pos_x, pos_y, text);
}

void Frame::text(Font const* font, int pos_x, int pos_y, char const* fmt, ...)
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

void Frame::text(Font const* font, Panel panel, int pos_x, int pos_y, std::string const& text)
{
    this->text(font, panel, LCDColor::On, pos_x, pos_y, text);
}

void Frame::text(Font const* font, Panel panel, LCDColor color, int pos_x, int pos_y, const char* fmt, ...)
{
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int sz = vsnprintf(nullptr, 0, fmt, ap);
    char* buf = (char *) calloc(sz + 1, 1);
    vsnprintf(buf, sz+1, fmt, ap2);
    va_end(ap2);
    va_end(ap);
    text(font, panel, color, pos_x, pos_y, std::string(buf));
    free(buf);
}


bool Frame::priv::add_id(std::string const& id, int x, int y, int w, int h) const {
    if (!id.empty())
        app->p->ids.emplace_back(id, x, y, w, h);
    return !id.empty() && ids_with_events.contains(id);
}

}