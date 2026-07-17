#ifndef WMDOCKAPPS_FONT_HH
#define WMDOCKAPPS_FONT_HH

#include "wmdockapps.hh"
#include "image.hh"

namespace wmd {

struct Font {

    Font(class WMDockApp* app, XPM image_xpm, XPM null_char_xpm, uint8_t char_start_, size_t char_w_)
        :image(app->create_themed_image(image_xpm)),
         null_char(null_char_xpm ? app->create_themed_image(null_char_xpm) : image),
         char_start(char_start_),
         char_w(char_w_),
         has_null_char(null_char_xpm)
    {
        if (image->w % char_w_)
            throw std::logic_error("Bitmap width needs to be divisible by the number of characters.");
        if (has_null_char && (null_char->w != char_w_ || null_char->h != image->h))
            throw std::logic_error("Null char character size does not match.");

        char_h = image->h;
    }

    Image const*  image;
    Image const*  null_char;
    uint8_t       char_start;
    size_t        char_w, char_h;
    bool          has_null_char;
};

}

#endif //WMDOCKAPPS_FONT_HH
