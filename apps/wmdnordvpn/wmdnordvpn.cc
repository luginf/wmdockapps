#include <wmdockapps.hh>

#include <atomic>
#include <thread>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "led.xpm"
#pragma GCC diagnostic pop

enum class State { Connected, Disconnected, Connecting, Error };

class NordVPN {
public:
    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] std::string connected_to() const { return *connected_to_.load(std::memory_order_acquire); }

    void update()
    {
        std::unique_ptr<FILE, int(*)(FILE*)> pipe(popen("nordvpn status", "r"), pclose);
        if (!pipe) {
            fprintf(stderr, "Cannot open nordvpn.\n");
            state_ = State::Error;
        }

        std::string out;
        char buf[4096];
        size_t n;
        while ((n = fread(buf, 1, sizeof buf, pipe.get())) > 0)
            out.append(buf, n);

        std::stringstream ss(out);
        std::string line;
        while (std::getline(ss, line, '\n')) {
            if (line.starts_with("Status: ")) {
                if (line.substr(8) == "Connected")
                    state_ = State::Connected;
                else if (line.substr(8) == "Disconnected")
                    state_ = State::Disconnected;
                else if (line.substr(8) == "Connecting")
                    state_ = State::Connecting;
                else
                    state_ = State::Error;
            }
            if (line.starts_with("Country: ")) {
                std::string country = line.substr(9);
                std::transform(country.begin(), country.end(), country.begin(), ::toupper);
                connected_to_.store(std::make_shared<const std::string>(country), std::memory_order_release);
            }
        }
    }

    void connect_to(std::string const& location)
    {
        std::thread([&]{ system(std::string("nordvpn c " + location).c_str()); }).detach();
    }

    void disconnect()
    {
        std::thread([]{ system("nordvpn d"); }).detach();
    }

private:
    std::atomic<State> state_ = State::Disconnected;
    std::atomic<std::shared_ptr<const std::string>> connected_to_ { std::make_shared<const std::string>("") };
};

int main(int argc, char* argv[])
{
    // initialize dock
    wmd::CustomArgs args = {
        { 'l', "locations", "List of possible locations to connect to (comma separated, up to 3)", wmd::ArgType::String },
        { 'b', "backlight", "Backlight if connected", wmd::ArgType::Boolean },
    };
    wmd::WMDockApp app(argc, argv, args, "wmdnordvpn", "A dockapp that provides interface to `nordvpn` application.");

    // get locations
    std::vector<std::string> locations;
    if (!app.option_s("locations")) {
        locations.emplace_back("UNITED_STATES");
    } else {
        std::stringstream ss(*app.option_s("locations"));
        std::string loc;
        while (std::getline(ss, loc, ',')) {
            if (locations.size() <= 3) {
                std::transform(loc.begin(), loc.end(), loc.begin(), ::toupper);
                locations.emplace_back(loc);
            }
        }
    }

    // other options
    auto leds = app.create_color_image(led);
    bool backlight_if_connected = app.option_b("backlight");
    bool select_vpn = false;
    bool confirm_disconnect = false;

    NordVPN nordvpn;

    // set the transparent area
    app.draw_panel_to_mask(3, 3, 58, 42);
    app.draw_image_to_mask(leds, 27, 50, 0, 0, 35, 11);

    // main loop
    while (auto frame = app.next_frame(std::chrono::milliseconds {100})) {

        nordvpn.update();

        if (select_vpn) {
            frame.panel(3, 3, 58, 42, wmd::Panel::Warning);
            for (size_t i = 0; i < 3; ++i) {
                if (locations.size() > i) {
                    frame.text({ wmd::Panel::Warning }, 8, 9 + (i * 11), locations[i].substr(0, 8));
                    if (auto e = frame.event_area(locations[i], 8, 9 + (i * 11), 56, 11); e) {
                        if (e->button == wmd::MouseButton::Left)
                            nordvpn.connect_to(locations[i]);
                        select_vpn = false;
                    }
                }
            }

        } else if (confirm_disconnect) {
            if (auto e = frame.panel("#panel", 3, 3, 58, 42, wmd::Panel::Warning); e) {
                if (e->button == wmd::MouseButton::Right) {
                    nordvpn.disconnect();
                }
                confirm_disconnect = false;
            }

            frame.text({ wmd::Panel::Warning, wmd::Align::Center }, 33, 9, "UNLINK");
            frame.text({ wmd::Panel::Warning, wmd::Align::Center }, 33, 21, "RIGHT");
            frame.text({ wmd::Panel::Warning, wmd::Align::Center }, 33, 32, "CLICK");

        } else if (nordvpn.state() == State::Disconnected) {
            if (frame.panel("#panel", 3, 3, 58, 42))
                select_vpn = true;

            frame.text(wmd::Align::Center, 33, 9, "NORDVPN");
            frame.text(wmd::Align::Center, 33, 32, "OFFLINE");
            frame.draw(leds, 27, 50, 0, 22, 0, 11);

        } else if (nordvpn.state() == State::Connecting) {
            if (frame.panel("#panel", 3, 3, 58, 42))
                select_vpn = true;

            frame.text(wmd::Align::Center, 33, 15, "CONNECT");
            frame.text(wmd::Align::Center, 33, 25, "ING...");
            frame.draw(leds, 27, 50, 0, 11, 0, 11);

        } else if (nordvpn.state() == State::Connected) {
            wmd::Panel panel = backlight_if_connected ? wmd::Panel::Backlight : wmd::Panel::Normal;
            if (frame.panel("#panel", 3, 3, 58, 42, panel))
                confirm_disconnect = true;

            frame.text({ panel, wmd::Align::Center }, 33, 9, "NORDVPN");
            frame.text({ panel, wmd::Align::Center }, 33, 32, nordvpn.connected_to().substr(0, 8));
            frame.draw(leds, 27, 50, 0, 0, 0, 11);

        } else if (nordvpn.state() == State::Error) {
            frame.panel(3, 3, 58, 42, wmd::Panel::Error);
            frame.text({ wmd::Panel::Error, wmd::Align::Center }, 33, 20, "ERROR");

        }

        // render the image in the dock
        frame.render();
    }
}