/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#include "frame_priv.hh"

#include <cctype>
#include <cstdarg>

#include <poll.h>

#include <X11/keysym.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>

#include "font.hh"
#include "image.hh"
#include "wmdockapp_priv.hh"
#include "wmdockapps.hh"

namespace wmd {

static unsigned long xcolor(RGBColor const& c)
{
    return ((uint32_t) c.r << 16) | ((uint32_t) c.g << 8) | c.b;
}

// Under a real WindowMaker Dock, app_win is typically withdrawn once the
// window manager takes over icon_win, so focusing it can fail. Only ever
// focus a window that is actually mapped and viewable, to avoid provoking
// an X error (or worse) against a window the WM has taken away from us.
static void focus_if_viewable(Display* dpy, Window win)
{
    XWindowAttributes attrs;
    if (XGetWindowAttributes(dpy, win, &attrs) && attrs.map_state == IsViewable)
        XSetInputFocus(dpy, win, RevertToParent, CurrentTime);
}

// answers a paste request against whatever set_clipboard() last stored,
// offering it as plain text (UTF8_STRING/STRING) once this app owns CLIPBOARD
static void answer_selection_request(Display* dpy, Atom targets_atom, Atom utf8_atom, std::string const& clipboard_text,
                                      XSelectionRequestEvent const& req)
{
    XSelectionEvent notify{};
    notify.type = SelectionNotify;
    notify.requestor = req.requestor;
    notify.selection = req.selection;
    notify.target = req.target;
    notify.time = req.time;
    notify.property = None; // refuse by default

    if (req.property != None) {
        if (req.target == targets_atom) {
            Atom targets[] = { targets_atom, utf8_atom, XA_STRING };
            XChangeProperty(dpy, req.requestor, req.property, XA_ATOM, 32, PropModeReplace,
                             (unsigned char*) targets, 3);
            notify.property = req.property;
        } else if (req.target == utf8_atom || req.target == XA_STRING) {
            XChangeProperty(dpy, req.requestor, req.property, req.target, 8, PropModeReplace,
                             (unsigned char const*) clipboard_text.data(), (int) clipboard_text.size());
            notify.property = req.property;
        }
    }

    XSendEvent(dpy, req.requestor, False, NoEventMask, (XEvent*) &notify);
}

Frame::Frame(class WMDockApp* app, std::chrono::milliseconds max_wait)
    : p(std::make_unique<Frame::priv>(app))
{
    auto dpy = p->app->p->dpy;
    auto& ids = p->app->p->ids;

    p->ids_with_events.clear();
    p->key_events.clear();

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
                // clicking the dock app grabs keyboard focus, so key events start flowing
                focus_if_viewable(dpy, p->app->p->icon_win);
                for (auto w = ids.rbegin(); w != ids.rend(); ++w) {
                    if (e.xbutton.x >= w->x && e.xbutton.x < w->x + w->w && e.xbutton.y >= w->y && e.xbutton.y < w->y + w->h) {
                        p->ids_with_events.emplace(w->id, Event {
                            .button = (MouseButton) (e.xbutton.button - 1),
                            .pos_x = e.xbutton.x,
                            .pos_y = e.xbutton.y
                        });
                        break;
                    }
                }
                break;
            case KeyPress: {
                char buf[8];
                KeySym ks = NoSymbol;
                int n = XLookupString(&e.xkey, buf, sizeof(buf) - 1, &ks, nullptr);
                buf[n < 0 ? 0 : n] = '\0';

                KeyEvent ke;
                if (n == 1 && isprint((unsigned char) buf[0]))
                    ke.ch = buf[0];
                switch (ks) {
                    case XK_Return:
                    case XK_KP_Enter:   ke.special = SpecialKey::Enter; break;
                    case XK_BackSpace:  ke.special = SpecialKey::Backspace; break;
                    case XK_Escape:     ke.special = SpecialKey::Escape; break;
                    case XK_Tab:        ke.special = SpecialKey::Tab; break;
                    case XK_Delete:     ke.special = SpecialKey::Delete; break;
                    default: break;
                }
                if (ke.ch || ke.special != SpecialKey::NoSpecial)
                    p->key_events.push_back(ke);
                break;
            }
            case Expose:
                render();
                break;
            case ClientMessage:
                if ((Atom) e.xclient.data.l[0] == p->app->p->delete_window)
                    p->running = false;
                break;
            case SelectionRequest:
                answer_selection_request(dpy, p->app->p->targets_atom, p->app->p->utf8_string_atom,
                                          p->app->p->clipboard_text, e.xselectionrequest);
                break;
            case SelectionClear:
                // another app took ownership of the clipboard; nothing to do
                break;
            default: break;
        }
    }

    ids.clear();
}

Frame::~Frame() = default;

std::vector<KeyEvent> const& Frame::keys() const
{
    return p->key_events;
}

Frame::operator bool() const
{
    return p->running;
}

void Frame::draw_point(Color const& color, int pos_x, int pos_y)
{
    p->set_xcolor(color);
    XDrawPoint(p->app->p->dpy, p->app->p->buffer, p->app->p->gc, pos_x, pos_y);
}

void Frame::draw_line(Color const& color, int x1, int y1, int x2, int y2)
{
    p->set_xcolor(color);
    XDrawLine(p->app->p->dpy, p->app->p->buffer, p->app->p->gc, x1, y1, x2, y2);
}

void Frame::draw_rectangle(Color const& color, int x, int y, unsigned int w, unsigned int h, bool filled)
{
    p->set_xcolor(color);
    if (filled)
        XFillRectangle(p->app->p->dpy, p->app->p->buffer, p->app->p->gc, x, y, w, h);
    else
        XDrawRectangle(p->app->p->dpy, p->app->p->buffer, p->app->p->gc, x, y, w, h);
}

std::optional<Event> Frame::draw(std::string const& id, Image const* image, Color const& color, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    auto dpy = p->app->p->dpy;
    auto gc = p->app->p->gc;
    auto buffer = p->app->p->buffer;

    if (image->mask != None) {
        XSetClipMask(dpy, gc, image->mask);
        XSetClipOrigin(dpy, gc, pos_x - src_x, pos_y - src_y);
    }

    Pixmap src = image->image(p->app->p->config.theme(), color);
    XCopyArea(dpy, src, buffer, gc, src_x, src_y, w ? w : (image->w - src_x), h ? h : (image->h - src_y), pos_x, pos_y);
    XSetClipMask(dpy, gc, None);

    return event_area(id, pos_x, pos_y, (image->w - src_x), h ? h : (image->h - src_y));
}

std::optional<Event> Frame::draw(std::string const& id, Image const* image, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    return draw(id, image, Color {}, pos_x, pos_y, src_x, src_y, w, h);
}

void Frame::draw(Image const* image, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    (void) draw("", image, pos_x, pos_y, src_x, src_y, w, h);
}

void Frame::draw(Image const* image, Color const& color, int pos_x, int pos_y, int src_x, int src_y, int w, int h)
{
    (void) draw("", image, color, pos_x, pos_y, src_x, src_y, w, h);
}

void Frame::text(TextConfig const& cfg, int pos_x, int pos_y, char const* fmt, ...)
{
    Font const* font = cfg.font;
    if (font == nullptr)
        font = p->app->font_medium();

    // get parameters
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int sz = vsnprintf(nullptr, 0, fmt, ap);
    char* buf = (char *) calloc(sz + 1, 1);
    vsnprintf(buf, sz+1, fmt, ap2);
    va_end(ap2);
    va_end(ap);

    // calculate text position
    int w = (int) sz * font->char_w;
    if (cfg.align == Align::Center)
        pos_x -= w / 2;
    else if (cfg.align == Align::Right)
        pos_x -= w;

    // draw chars
    const char* c = buf;
    while (*c) {
        auto cp = font->char_pos(*c);

        if (cp.null_x)
            draw(font->image, cfg.color, pos_x, pos_y, *cp.null_x, *cp.null_y, cp.w, cp.h);

        if (cp.x)
            draw(font->image, cfg.color, pos_x, pos_y, *cp.x, *cp.y, cp.w, cp.h);

        pos_x += (int) cp.w;
        ++c;
    }

    free(buf);
}

std::optional<Event> Frame::panel(std::string const& id, int x, int y, int w, int h, Panel type)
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

    draw_rectangle(c.bg, x + 4, y + 4, (uint32_t) (w - 6), (uint32_t) (h - 6), true);

    draw_line(c.bevel_dark, x+1, y, x+w-2, y);
    draw_line(c.bevel_dark, x, y+1, x, y+h-2);
    draw_line(c.bevel_dark, x, y+h-2, x+w-3, y+h-2);
    draw_line(c.bevel_dark, x+w-2, y, x+w-2, y+h-3);
    draw_point(c.bevel_dark, x+1, y+1);

    draw_line(c.bevel_dark_2, x+2, y+1, x+w-3, y+1);
    draw_line(c.bevel_dark_2, x+1, y+2, x+1, y+h-3);
    draw_point(c.bevel_dark_2, x+2, y+2);

    draw_line(c.bevel_dark_3, x+3, y+2, x+w-3, y+2);
    draw_line(c.bevel_dark_3, x+2, y+3, x+2, y+h-3);
    draw_point(c.bevel_dark_3, x+3, y+3);

    draw_line(c.bevel_dark_4, x+4, y+3, x+w-3, y+3);
    draw_line(c.bevel_dark_4, x+3, y+4, x+3, y+h-3);
    draw_point(c.bevel_dark_4, x+4, y+4);

    draw_line(c.bevel_light, x+1, y+h-1, x+w-2, y+h-1);
    draw_line(c.bevel_light, x+w-1, y+1, x+w-1, y+h-2);
    draw_point(c.bevel_light, x+w-2, y+h-2);

    return event_area(id, x, y, w, h);
}

void Frame::panel(int x, int y, int w, int h, Panel type)
{
    (void) panel("", x, y, w, h, type);
}

std::optional<Event> Frame::event_area(std::string const& id, int x, int y, int w, int h)
{
    if (!id.empty()) {
        p->app->p->ids.emplace_back(id, x, y, w, h);  // add event for the next frame

        // return event from the previous frame
        auto it = p->ids_with_events.find(id);
        if (it != p->ids_with_events.end())
            return it->second;
    }

    return {};
}

std::optional<Event> Frame::button(std::string const& text_, int x, int y, int w, int h, bool toggled, Font const* font)
{
    Color light  { 240, 240, 240 };
    Color dark   {   0,   0,   0 };
    Color corner { 131, 131, 131 };
    Color bg     { 172, 172, 172 };

    draw_rectangle(bg, x, y, x+w, y+h, true);
    draw_line(toggled ? dark : light, x, y, x+w, y);
    draw_line(toggled ? dark : light, x, y, x, y+h);
    draw_line(toggled ? light : dark, x, y+h-1, x+w, y+h-1);
    draw_line(toggled ? light : dark, x+w-1, y, x+w-1, y+h);
    draw_point(corner, x, y+h-1);
    draw_point(corner, x+w-1, y);

    if (font == nullptr)
        font = p->app->font_tiny();

    int t = toggled ? 1 : 0;
    if (!text_.empty() && text_[0] != '#')
        text({ font, dark, Align::Center }, x + (w/2) + t, y + 2 + t, text_);

    return event_area(text_, x, y, w, h);
}

void Frame::graph(int x, int y, int w, int h, Direction dir, GraphFunction graph_f, void const* data)
{
    auto get_segments = [&](size_t i) {
        auto lines = graph_f(i, data);
        std::vector<GraphSegment> gss;
        if (auto line = std::get_if<GraphSegment>(&lines); line)
            gss.push_back(*line);
        else if (auto ls = std::get_if<std::vector<GraphSegment>>(&lines); ls)
            gss = *ls;
        return gss;
    };

    if (dir == Direction::Horizontal) {
        int xx = x;
        for (int i = 0; i < w; ++i) {
            for (GraphSegment const& gs: get_segments(i)) {
                draw_line(gs.color, xx, y + (int) ((double) h * (1.0 - std::clamp(gs.start, 0.0, 1.0))), xx, y + (int) ((double) h * (1.0 - std::clamp(gs.end, 0.0, 1.0))));
            }
            ++xx;
        }
    } else if (dir == Direction::HorizontalInv) {
        int xx = x + w - 1;
        for (int i = 0; i < w; ++i) {
            for (GraphSegment const& gs: get_segments(i)) {
                draw_line(gs.color, xx, y + (int) ((double) h * (1.0 - std::clamp(gs.start, 0.0, 1.0))), xx, y + (int) ((double) h * (1.0 - std::clamp(gs.end, 0.0, 1.0))));
            }
            --xx;
        }
    } else if (dir == Direction::Vertical) {
        int yy = y;
        for (int i = 0; i < h; ++i) {
            for (GraphSegment const& gs: get_segments(i)) {
                draw_line(gs.color, x + (int) ((double) w * (std::clamp(gs.start, 0.0, 1.0))), yy, x + (int) ((double) w * (std::clamp(gs.end, 0.0, 1.0))), yy);
            }
            ++yy;
        }
    }
}

void Frame::graph(int x, int y, int w, int h, Direction dir, Graph const& graph)
{
    this->graph(x, y, w, h, dir, [](size_t i, void const* data) -> GraphLine {
        auto const* g = (Graph const* ) data;
        if (i >= g->size())
            return GraphSegment { 0.0, 0.0, {} };
        return g->at(i);
    }, (void const *) &graph);
}

void Frame::render()
{
    auto X = p->app->p.get();
    XCopyArea(X->dpy, X->buffer, X->icon_win, X->gc, 0, 0, X->size, X->size, 0, 0);
    XFlush(X->dpy);
}

void Frame::priv::set_xcolor(Color const& color) const
{
    RGBColor const& fg = color.p->rgb_color ? *color.p->rgb_color : app->p->config.theme().color(color.p->panel, color.p->lcd_color);
    XSetForeground(app->p->dpy, app->p->gc, xcolor(fg));
}

}