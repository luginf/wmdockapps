/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#ifndef WMDOCKAPPS_FONT_HH
#define WMDOCKAPPS_FONT_HH

#include "wmdockapps.hh"
#include "image.hh"

namespace wmd {

struct Font {

    Font(class WMDockApp* app, XPM image_xpm, XPM null_char_xpm, uint8_t char_start_, size_t char_w_)
        :image(app->create_lcd_image(image_xpm)),
         null_char(null_char_xpm ? app->create_lcd_image(null_char_xpm) : image),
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
