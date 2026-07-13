#include "../../lib/wmdockapps.hh"

#include <ctime>
#include <format>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "lcd.xpm"
#pragma GCC diagnostic pop

constexpr int WEEK_X = 9,  WEEK_Y = 7;
constexpr int CLOCK_X = 7, CLOCK_Y = 18;
constexpr int SEC_X = 46,  SEC_Y = 41;
constexpr int AMPM_X = 8,  AMPM_Y = 40;
constexpr int DATE_X = 8,  DATE_Y = 51;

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
        auto hour = std::format("{:2}", hs24 ? tm.tm_hour : tm.tm_hour > 12 ? tm.tm_hour - 12 : tm.tm_hour);
        frame.text(app.font_large_digits(), CLOCK_X, CLOCK_Y, hour);
        frame.draw(lcd, wmd::LCDColor::On, CLOCK_X + 24, CLOCK_Y + 6, 0, 9, 2, 10);
        frame.text(app.font_large_digits(), CLOCK_X + 28, CLOCK_Y, std::format("{:02}", tm.tm_min));

        // seconds
        frame.text(app.font_medium_lcd(), SEC_X, SEC_Y, std::format("{:02}", tm.tm_sec));

        // am/pm
        frame.draw(lcd, wmd::LCDColor::Off, AMPM_X, AMPM_Y, 2, 9, 27, 29);
        if (!hs24) {
            if (tm.tm_hour <= 12)
                frame.draw(lcd, wmd::LCDColor::On, AMPM_X, AMPM_Y, 2, 9, 13, 29);
            else
                frame.draw(lcd, wmd::LCDColor::On, AMPM_X + 14, AMPM_Y, 16, 9, 13, 29);
        }

        // day of the month
        char buf[16];
        strftime(buf, sizeof(buf), "%b", &tm);
        for (char* p = buf; *p; ++p)
            *p = toupper(*p);
        frame.text(app.font_medium_lcd(), DATE_X, DATE_Y, buf);
        frame.text(app.font_medium_lcd(), DATE_X + 21, DATE_Y, std::to_string(tm.tm_mday));
        frame.text(app.font_medium_lcd(), DATE_X + 38, DATE_Y, std::to_string(tm.tm_year - 100));

        frame.render();
    }
}