#include "../../lib/wmdockapps.hh"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "sun.xpm"
#include "digits.xpm"
#include "bitmap.xpm"
#pragma GCC diagnostic pop

int main(int argc, char* argv[])
{
    bool backlight = false;

    wmd::WMDockApp app(argc, argv, "wmdsample", "WMDSample");

    auto const& sun = app.create_color_image(pixmap);
    auto const& digits_ = app.create_themed_image(digits);
    auto const& bitmap_ = app.create_bitmap(bitmap);

    app.set_transparency_panel(3, 3, 58, 58);

    while (auto frame = app.next_frame()) {
        if (frame.panel("#panel", 3, 3, 58, 58, backlight ? wmd::Panel::Backlight : wmd::Panel::Normal))
            backlight = !backlight;

        frame.text(app.font_medium(), wmd::LCDColor::On, 10, 12, "HELLO");
        frame.draw(sun, 10, 30);

        frame.render();
    }
}