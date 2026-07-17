#ifndef WMDOCKAPPS_IMAGE_HH
#define WMDOCKAPPS_IMAGE_HH

#include "wmdockapps.hh"

#include <utility>
#include <X11/Xlib.h>

namespace wmd {

struct Image {
    Image(Display* dpy, XPM xpm);
    ~Image();

    WMD_NON_COPYABLE(Image)
    WMD_NON_MOVEABLE(Image)

    Pixmap image = None;
    Pixmap mask  = None;
    unsigned int w = 0, h = 0;

private:
    Display* dpy;
};

struct Bitmap {
    Image const *off, *dim, *on, *bright;
};


} // wmd

#endif //WMDOCKAPPS_IMAGE_HH
