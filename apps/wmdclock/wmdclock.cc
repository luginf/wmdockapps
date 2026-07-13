#include "../../lib/wmdockapps.hh"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "lcd.xpm"
#pragma GCC diagnostic pop

int main(int argc, char* argv[])
{
    bool hs24 = false;

    wmd::WMDockApp app(argc, argv, "wmdclock", "WMDClock");

    app.set_transparency_panel(3, 3, 58, 58);

    auto const& lcd = app.create_bitmap(pixmap);

    while (auto frame = app.next_frame()) {
        if (frame.panel("#panel", 3, 3, 58, 58))
            hs24 = !hs24;

        frame.draw(lcd, wmd::LCDColor::Off, 9, 7, 0, 0, 47, 7);
        frame.draw(lcd, wmd::LCDColor::On, 9, 7, 0, 0, 6, 7);

        frame.text(app.font_large_digits(), wmd::LCDColor::On, 7, 16, "12");
        frame.draw(lcd, wmd::LCDColor::On, 31, 22, 0, 9, 2, 10);
        frame.text(app.font_large_digits(), wmd::LCDColor::On, 35, 16, "48");

        frame.render();
    }
}