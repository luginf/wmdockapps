#include "../../lib/wmdockapps.hh"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "sun.xpm"
#include "digits.xpm"
#include "bitmap.xpm"
#include "font_large_digits.xpm"
#include "font_large_null.xpm"
#pragma GCC diagnostic pop

int main(int argc, char* argv[])
{
    bool backlight = false;

    wmd::init(argc, argv, "wmdsample", "WMDSample");

    /*
    auto font_large_img = wmd::Image::themed_bitmap(font_large_digits);
    auto font_large_null_img = wmd::Image::themed_bitmap(font_large_null);
    wmd::Font font_large(std::move(font_large_img), std::move(font_large_null_img),
        '0', '9', 12, 21, 10);
        */

    auto sun = wmd::Image::color_image(pixmap);
    auto digits_ = wmd::Image::themed_lcd_image(digits);
    auto bitmap_ = wmd::Image::themed_bitmap(bitmap);


    // wmd::transparency_mask(bg_xpm);
    wmd::transparency_panel(3, 3, 58, 58);

    while (wmd::running()) {
        wmd::do_events();

        wmd::new_frame();
        // wmd::draw(bg, 0, 0);
        if (wmd::panel("#panel", 3, 3, 58, 58, backlight ? wmd::Panel::Backlight : wmd::Panel::Normal))
            backlight = !backlight;

        // TODO...
        if (wmd::draw("#sun", sun, 8, 8))
            printf("Sun!\n");

        wmd::draw(digits_, 34, 10);

        wmd::draw(bitmap_, wmd::LCDColor::Off, 10, 35);
        wmd::draw(bitmap_, wmd::LCDColor::Dim, 21, 35);
        wmd::draw(bitmap_, wmd::LCDColor::On, 32, 35);
        wmd::draw(bitmap_, wmd::LCDColor::Bright, 43, 35);

        wmd::render();
    }

    wmd::finalize();
}