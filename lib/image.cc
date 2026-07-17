#include "image.hh"

#include <X11/xpm.h>

namespace wmd {

Image::Image(Display* dpy_, XPM xpm)
    : dpy(dpy_)
{
    auto root = RootWindow(dpy, DefaultScreen(dpy));

    XpmAttributes attr {};
    attr.valuemask = 0;
    if (XpmCreatePixmapFromData(dpy, root, xpm, &image, &mask, &attr) != XpmSuccess)
        throw std::runtime_error("Could not load XPM pixmap.");

    Window win;
    int x, y;
    unsigned int p1, p2;
    XGetGeometry(dpy, image, &win, &x, &y, &w, &h, &p1, &p2);
}

Image::~Image()
{
    XFreePixmap(dpy, image);
    XFreePixmap(dpy, mask);
}

} // wmd
