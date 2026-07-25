#include "../../include/wmdockapps.hh"

#include <ctime>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "lcd.xpm"
#pragma GCC diagnostic pop

constexpr int WEEK_X = 9,  WEEK_Y  = 6;
constexpr int CLOCK_X = 7, CLOCK_Y = 17;
constexpr int SEC_X = 46,  SEC_Y   = 40;
constexpr int AMPM_X = 8,  AMPM_Y  = 39;
constexpr int DATE_X = 8,  DATE_Y  = 50;

int main(int argc, char* argv[])
{
    bool hs24 = false;

    wmd::WMDockApp app(argc, argv, {
        { .short_opt = 'H', .long_opt = "hours", .help_text = "Start with a 12 (AM/PM) or 24 hours clock", .arg_type = wmd::ArgType::Integer },
        { .short_opt = 'D', .long_opt = "date-inv", .help_text = "Invert date to '01 JAN 00' format", .arg_type = wmd::ArgType::Boolean },
        { .short_opt = 's', .long_opt = "simple", .help_text = "Activate simple mode -- show only time", .arg_type = wmd::ArgType::Boolean },
    }, "wmdclock", "A simple clock dock app for WindowMaker");

    if (auto ohs = app.option_i("hours"); ohs) {
        if (*ohs != 12 && *ohs != 24) {
            fprintf(stderr, "'hours' parameter needs to be either 12 or 24.\n");
            exit(EXIT_FAILURE);
        }
        hs24 = (*ohs == 24);
    }

    bool date_inv = app.option_b("date-inv");
    bool simple = app.option_b("simple");

    auto const& lcd = app.create_lcd_bitmap(pixmap);

    app.draw_panel_to_mask(3, 3, 58, 58);

    while (auto frame = app.next_frame()) {
        if (frame.panel("#panel_colors", 3, 3, 58, 58))
            hs24 = !hs24;

        // get current time
        std::time_t t = std::time(nullptr);
        std::tm tm{};
        localtime_r(&t, &tm);

        // time
        int yp = simple && hs24 ? 4 : 0;
        frame.text(app.font_large(), CLOCK_X, CLOCK_Y + yp, "%2d", hs24 ? tm.tm_hour : tm.tm_hour > 12 ? tm.tm_hour - 12 : tm.tm_hour);
        frame.draw(lcd, { wmd::Panel::Normal, wmd::LCDColor::On }, CLOCK_X + 24, CLOCK_Y + 6 + yp, 0, 9, 2, 10);
        frame.text(app.font_large(), CLOCK_X + 28, CLOCK_Y + yp, "%02d", tm.tm_min);

        // am/pm
        if (!hs24) {
            int xp = simple ? 10 : 0;
            frame.draw(lcd, { wmd::Panel::Normal, wmd::LCDColor::Off }, AMPM_X + xp, AMPM_Y + yp, 2, 9, 27, 29);
            if (tm.tm_hour < 12)
                frame.draw(lcd, { wmd::Panel::Normal, wmd::LCDColor::On }, AMPM_X + xp, AMPM_Y + yp, 2, 9, 13, 29);
            else
                frame.draw(lcd, { wmd::Panel::Normal, wmd::LCDColor::On }, AMPM_X + 14 + xp, AMPM_Y + yp, 16, 9, 13, 29);
        }

        if (!simple) {
            // weekday
            frame.draw(lcd, { wmd::Panel::Normal, wmd::LCDColor::Off }, WEEK_X, WEEK_Y, 0, 0, 48, 9);
            frame.draw(lcd, { wmd::Panel::Normal, wmd::LCDColor::On }, WEEK_X + (tm.tm_wday * 7), WEEK_Y, tm.tm_wday * 7, 0, 6, 9);

            // seconds
            frame.text(app.font_medium(), SEC_X, SEC_Y, "%02d", tm.tm_sec);

            // day of the month
            char buf[16];
            strftime(buf, sizeof(buf), "%b", &tm);
            for (char* p = buf; *p; ++p)
                *p = toupper(*p);
            if (!date_inv) {
                frame.text(app.font_medium(), DATE_X, DATE_Y, std::string(buf));
                frame.text(app.font_medium(), DATE_X + 21, DATE_Y, std::to_string(tm.tm_mday));
            } else {
                frame.text(app.font_medium(), DATE_X, DATE_Y, std::to_string(tm.tm_mday));
                frame.text(app.font_medium(), DATE_X + 16, DATE_Y, std::string(buf));
            }
            frame.text(app.font_medium(), DATE_X + 38, DATE_Y, std::to_string(tm.tm_year - 100));
        }

        frame.render();
    }
}