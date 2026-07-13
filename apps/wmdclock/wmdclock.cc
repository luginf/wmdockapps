#include "../../lib/wmdockapps.hh"

#include <ctime>
#include <format>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "lcd.xpm"
#pragma GCC diagnostic pop

constexpr int WEEK_X = 9, WEEK_Y = 8;
constexpr int CLOCK_X = 7, CLOCK_Y = 19;

int main(int argc, char* argv[])
{
    bool hs24 = false;

    wmd::WMDockApp app(argc, argv, "wmdclock", "WMDClock");
    app.set_transparency_panel(3, 3, 58, 58);

    auto const& lcd = app.create_bitmap(pixmap);

    while (auto frame = app.next_frame()) {
        if (frame.panel("#panel", 3, 3, 58, 58))
            hs24 = !hs24;

        // get current time
        std::time_t t = std::time(nullptr);
        std::tm tm{};
        localtime_r(&t, &tm);

        // weekday
        frame.draw(lcd, wmd::LCDColor::Off, WEEK_X, WEEK_Y, 0, 0, 48, 9);
        frame.draw(lcd, wmd::LCDColor::On, WEEK_X + (tm.tm_wday * 7), WEEK_Y, tm.tm_wday * 7, 0, 6, 9);

        // time
        frame.text(app.font_large_digits(), wmd::LCDColor::On, CLOCK_X, CLOCK_Y, std::format("{:2}", tm.tm_hour));
        frame.draw(lcd, tm.tm_sec % 2 ? wmd::LCDColor::On : wmd::LCDColor::Off, CLOCK_X + 24, CLOCK_Y + 6, 0, 9, 2, 10);
        frame.text(app.font_large_digits(), wmd::LCDColor::On, CLOCK_X + 28, CLOCK_Y, std::format("{:02}", tm.tm_min));

        frame.render();
    }
}