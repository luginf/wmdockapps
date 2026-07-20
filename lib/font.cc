#include "font.hh"

#include "wmdockapp_priv.hh"

namespace wmd {

Font::Font(WMDockApp* app, XPM image_xpm_, size_t char_w_, std::vector<CharSequence> const& char_seqs_, FontImageType type)
    : image(type == FontImageType::LCD ? app->create_lcd_image(image_xpm_) : app->create_lcd_bitmap(image_xpm_)),
      char_w(char_w_), char_h(image->h), char_seqs(char_seqs_)
{
    for (auto const& seq: char_seqs) {
        if (seq.first_ch == 0) {
            null_x = seq.x;
            null_y = seq.y;
            break;
        }
    }
}

Font::Position Font::char_pos(char c) const
{
    Position pos {
        .x = {},
        .y = {},
        .w = (unsigned) char_w,
        .h = (unsigned) char_h,
        .null_x = null_x,
        .null_y = null_y,
    };

    for (auto const& seq: char_seqs) {
        if (c >= seq.first_ch && c <= seq.last_ch) {
            pos.x = seq.x + ((c - seq.first_ch) * char_w);
            pos.y = seq.y;
            break;
        }
    }

    if ((pos.x && (*pos.x + char_w > image->w)) || (pos.y && (*pos.y + char_h > image->h))) {
        fprintf(stderr, "Font error: character '%c' is outside of image bounds.\n", c);
        pos.x = pos.y = {};
    }

    return pos;
}

}