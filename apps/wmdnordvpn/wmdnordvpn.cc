#include <wmdockapps.hh>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "led.xpm"
#pragma GCC diagnostic pop

class NordVPN {
public:
    bool connected() const { return false; }
};

int main(int argc, char* argv[])
{
    // initialize dock
    wmd::WMDockApp app(argc, argv, {}, "wmdnordvpn", "A dockapp that provides interface to `nordvpn` application.");
    auto leds = app.create_color_image(led);
    bool select_vpn = false;

    NordVPN nordvpn;

    // set the transparent area
    // (without setting a transparency, the whole dock background is black)
    app.draw_panel_to_mask(3, 3, 58, 42);
    app.draw_image_to_mask(leds, 37, 50, 0, 0, 23, 11);

    // main loop
    while (auto frame = app.next_frame(std::chrono::milliseconds {500})) {

        // draw panel, if user clicks the panel_colors then the result is true

        // draw leds
        if (select_vpn) {
            frame.panel(3, 3, 58, 42);

        } else if (nordvpn.connected()) {
            frame.panel(3, 3, 58, 42);
            frame.draw(leds, 37, 50, 0, 0, 23, 11);

        } else {
            if (frame.panel("#panel", 3, 3, 58, 42))
                select_vpn = true;

            frame.text(wmd::Align::Center, 33, 9, "NORDVPN");
            frame.text(wmd::Align::Center, 33, 32, "OFFLINE");
            frame.draw(leds, 37, 50, 0, 11, 23, 11);

        }

        // render the image in the dock
        frame.render();
    }
}