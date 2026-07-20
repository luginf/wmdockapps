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

class Font {
public:
    Font(WMDockApp* app, XPM image_xpm, size_t char_w, std::vector<CharSequence> const& char_seqs, FontImageType type);

    struct Position {
        std::optional<int> x, y;
        unsigned int       w, h;
        std::optional<int> null_x, null_y;
    };
    [[nodiscard]] Position char_pos(char c) const;

    Image const*              image;
    size_t                    char_w, char_h;
    std::vector<CharSequence> char_seqs;
    std::optional<int>        null_x, null_y;
};

}

#endif //WMDOCKAPPS_FONT_HH
