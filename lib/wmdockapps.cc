#include "wmdockapps.hh"

#include <string>
#include <stdexcept>
#include <thread>
#include <utility>

using namespace std::string_literals;

#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xproto.h>
#include <X11/xpm.h>
#include <X11/extensions/shape.h>

//
// WMDockApp
//

struct WMDockApp::priv {
    Display* dpy;
    Window root, app_win, icon_win;
    GC gc;

    void init_x(int argc, char* argv[], WMDockOpts& opt) {
        // detect things
        if ((dpy = XOpenDisplay(nullptr)) == nullptr)
            throw std::runtime_error("Unable to open display "s + XDisplayName(opt.display));
        root = RootWindow(dpy, DefaultScreen(dpy));

        // create windows
        app_win = XCreateSimpleWindow(dpy, root, 1, 1, opt.size, opt.size, 0, 0, 0);
        icon_win = XCreateSimpleWindow(dpy, app_win, 0, 0, opt.size, opt.size, 0, 0, 0);

        // class hint
        XClassHint class_hint;
        class_hint.res_name =  opt.instance_name.data();
        class_hint.res_class = opt.class_name.data();
        XSetClassHint(dpy, app_win, &class_hint);

        // delete atom
        Atom delete_window = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
        XSetWMProtocols(dpy, app_win, &delete_window, 1);
        XSetWMProtocols(dpy, icon_win, &delete_window, 1);

        // Set windowname
        XStoreName(dpy, app_win, opt.instance_name.c_str());
        XSetIconName(dpy, app_win, opt.instance_name.c_str());

        // set size hints
        XSizeHints size_hints;
        size_hints.x = 0;
        size_hints.y = 0;
        size_hints.min_width = (int) opt.size;
        size_hints.min_height = (int) opt.size;
        size_hints.max_width = (int) opt.size;
        size_hints.max_height = (int) opt.size;
        size_hints.base_width = (int) opt.size;
        size_hints.base_height = (int) opt.size;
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
    }
};

WMDockApp::WMDockApp(int argc, char* argv[], WMDockOpts opts_)
    : WMDockComponent(*this), opts(std::move(opts_)), p(std::make_unique<priv>())
{
    p->init_x(argc, argv, opts);
}

WMDockApp::~WMDockApp()
{
    XCloseDisplay(p->dpy);
}

void WMDockApp::run()
{
    init();

    XEvent e;

    for (;;) {
        while (XPending(p->dpy)) {
            XNextEvent(p->dpy, &e);

            switch (e.type) {

            }
        }

        XFlush(p->dpy);
        std::this_thread::sleep_for(std::chrono::milliseconds(opts.ms_between_frames));
    }
}

//
// WMDockComponent
//

struct WMDockComponent::priv {
    Pixmap bg_image, bg_image_mask;
};

WMDockComponent::WMDockComponent(WMDockApp& app)
    : p(std::make_unique<WMDockComponent::priv>()), app_(app)
{
}

void WMDockComponent::init()
{
    if (xpm_background()) {
        XpmAttributes attr;
        attr.valuemask = 0;
        if (XpmCreatePixmapFromData(app_.p->dpy, app_.p->root, xpm_background(), &p->bg_image, &p->bg_image_mask, &attr) != XpmSuccess)
            throw std::runtime_error("Could not load XPM pixmap.");

        XSetWindowBackgroundPixmap(app_.p->dpy, app_.p->icon_win, p->bg_image);
        XShapeCombineMask(app_.p->dpy, app_.p->icon_win, ShapeBounding, 0, 0, p->bg_image_mask, ShapeSet);
    }
}