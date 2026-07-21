#include "../../include/wmdockapps.hh"

int main(int argc, char* argv[])
{
    bool backlight = false;

    // initialize dock
    wmd::WMDockApp app(argc, argv, {}, "wmdsample", "WMDSample");

    // set the transparent area
    // (without setting a transparency, the whole dock background is black)
    app.draw_panel_to_mask(3, 3, 58, 58);

    // main loop
    while (auto frame = app.next_frame()) {

        // draw panel, if user clicks the panel_colors then the result is true
        if (frame.panel("#panel_colors", 3, 3, 58, 58, backlight ? wmd::Panel::Backlight : wmd::Panel::Normal))
            backlight = !backlight;

        // get current time
        std::time_t t = std::time(nullptr);
        std::tm tm {};
        localtime_r(&t, &tm);

        // draw time on LCD
        frame.text(app.font_large(), 10, 22,"%2d%02d", tm.tm_hour, tm.tm_min);

        // render the image in the dock
        frame.render();
    }
}

#if 0
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "lcd.xpm"
#include "bitmap.xpm"
#pragma GCC diagnostic pop

int main(int argc, char* argv[])
{
    std::vector<wmd::Panel> panels = {
        wmd::Panel::Normal,
        wmd::Panel::Backlight,
        wmd::Panel::Warning,
        wmd::Panel::Error,
    };
    size_t panel = 0;

    bool toggled = true;

    // initialize dock
    wmd::WMDockApp app(argc, argv, {}, "wmdsample");
    auto const& image = app.create_lcd_image(lcd);
    auto const& bitmap_ = app.create_lcd_bitmap(bitmap);

    // set the transparent area
    // (without setting a transparency, the whole dock background is black)
    app.draw_panel_to_mask(3, 3, 58, 38);
    app.draw_rectangle_to_mask(3, 45, 26, 12);

    // main loop
    while (auto frame = app.next_frame()) {

        frame.draw_rectangle({ 255, 255, 255 }, 0, 0, 64, 64);

        // draw panel, if user clicks the panel then the result is true
        bool next_panel = false;
        if (frame.panel("#panel", 3, 3, 58, 38, panels[panel]))
            next_panel = true;

        frame.graph(6, 6, 52, 32, wmd::Direction::HorizontalInv, [](size_t i, void const*) -> wmd::GraphLine {
            return wmd::GraphSegment { 0.0, ((double) i * 0.025), {} };
        });

        /*
        // get current time
        std::time_t t = std::time(nullptr);
        std::tm tm{};
        localtime_r(&t, &tm);

        // draw time on LCD
        //frame.text(app.font_medium_wide(), panels[panel], 10, 12, "%2d%02d", tm.tm_hour, tm.tm_min);
        frame.text({ app.font_tiny() }, 10, 12, "Start");
        frame.draw(image, panels[panel], 10, 22);
        frame.draw(bitmap_, { panels[panel], wmd::LCDColor::Off }, 10, 30);
        frame.draw(bitmap_, { panels[panel], wmd::LCDColor::Dim }, 15, 30);
        frame.draw(bitmap_, { panels[panel], wmd::LCDColor::On }, 20, 30);
        frame.draw(bitmap_, { panels[panel], wmd::LCDColor::Bright }, 25, 30);

        // frame.draw_line({ 0, 0, 255 }, 10, 10, 40, 30);

        if (frame.button("START", 3, 45, 26, 12, toggled)) {
            toggled = !toggled;
            printf("%d\n", toggled);
        }
         */

        // render the image in the dock
        frame.render();

        // update
        if (next_panel) {
            panel++;
            if (panel == 4)
                panel = 0;
        }
    }
}
#endif