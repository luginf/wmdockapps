#include "../../lib/wmdockapps.hh"

int main(int argc, char* argv[])
{
    bool backlight = false;

    // initialize dock
    wmd::WMDockApp app(argc, argv, "wmdsample", "WMDSample");

    // set the transparent area
    // (without setting a transparency, the whole dock background is black)
    app.set_transparency_panel(3, 3, 58, 58);

    // main loop
    while (auto frame = app.next_frame()) {

        // draw panel, if user clicks the panel then the result is true
        if (frame.panel("#panel", 3, 3, 58, 58, backlight ? wmd::Panel::Backlight : wmd::Panel::Normal))
            backlight = !backlight;

        // get current time
        std::time_t t = std::time(nullptr);
        std::tm tm{};
        localtime_r(&t, &tm);

        // draw time on LCD
        frame.text(app.font_large_digits(), 10, 22,"%2d%02d", tm.tm_hour, tm.tm_min);

        // render the image in the dock
        frame.render();
    }
}