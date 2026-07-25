#include <cstdio>
#include <sys/statvfs.h>

#include <algorithm>

#include <wmdockapps.hh>

struct Volume {
    std::string name;
    std::string uname;
    size_t      gb;
    double      usage;
};

static std::vector<Volume> volumes;

static void update_disk_usage()
{
    for (auto& volume: volumes) {
        struct statvfs s;
        if (statvfs(volume.name.c_str(), &s) != 0) {
            fprintf(stderr, "Could not open '%s' for reading.\n", volume.name.c_str());
            exit(EXIT_FAILURE);
        }

        volume.gb = s.f_bavail * s.f_frsize / 1073741824;
        volume.usage = (double) (s.f_blocks - s.f_bavail) / (double) s.f_blocks;
    }
}

int main(int argc, char* argv[])
{
    // parse options

    wmd::CustomArgs args {
        { 'w', "wait", "Wait time between frames, in milliseconds (default: 5000)", wmd::ArgType::Integer },
        { 'V', "volumes", "Comma-separated list of volumes (ex.: /,/mnt)", wmd::ArgType::String },
    };
    wmd::WMDockApp app(argc, argv, args, "wmdvolume", "Dock app that displays disk usage.");

    bool show_sz = false;
    double threshold = 0.8;
    int wait = app.option_i("wait").value_or(800);

    if (!app.option_s("volumes")) {
        fprintf(stderr, "Option '-V' (--volumes) is mandatory.\n");
        exit(EXIT_FAILURE);
    }

    std::stringstream ss(*app.option_s("volumes"));
    std::string vol;

    while (std::getline(ss, vol, ',')) {
        std::string uname;
        std::transform(vol.begin(), vol.end(), std::back_inserter(uname), ::toupper);
        volumes.emplace_back(vol, uname);
    }

    // main loop

    app.draw_panel_to_mask(3, 3, 58, 58);

    while (wmd::Frame frame = app.next_frame(std::chrono::milliseconds{wait})) {

        update_disk_usage();

        // panel
        if (frame.panel("#panel", 3, 3, 58, 58))
            show_sz = !show_sz;

        auto draw_volume = [&](size_t i, int y) {
            if (i >= volumes.size())
                return;

            frame.text(app.font_small(), 8, y, volumes[i].uname.substr(0, 10));

            if (volumes.size() < 3 || !show_sz) {
                wmd::LCDColor sqc = wmd::LCDColor::Dim;
                frame.draw_line(sqc, 9, y + 7, 55, y + 7);
                frame.draw_line(sqc, 9, y + 13, 55, y + 13);
                frame.draw_line(sqc, 8, y + 8, 8, y + 12);
                frame.draw_line(sqc, 56, y + 8, 56, y + 12);

                frame.draw_rectangle(wmd::LCDColor::Off, 10, y + 9, 45, 3, true);
                frame.draw_rectangle(wmd::LCDColor::On, 10, y + 9, 45 * volumes[i].usage, 3, true);
                if (volumes[i].usage > threshold)
                    frame.draw_rectangle(wmd::LCDColor::Bright, 10 + (threshold * 45), y + 9, 45 * (volumes[i].usage - threshold), 3, true);
            }

            if (volumes.size() < 3 || show_sz) {
                int yy = volumes.size() < 3 ? y + 16 : y + 8;
                if (volumes[i].gb > 1024) {
                    frame.text({ app.font_small(), wmd::Align::Right }, 44, yy, "%zu", volumes[i].gb / 1024);
                    frame.text({ app.font_small(), wmd::Align::Right }, 56, yy, "TB");
                } else {
                    frame.text({ app.font_small(), wmd::Align::Right }, 44, yy, "%zu", volumes[i].gb);
                    frame.text({ app.font_small(), wmd::Align::Right }, 56, yy, "GB");
                }
            }
        };

        for (size_t i = 0; i < std::min(volumes.size(), (size_t) 3); ++i)
            draw_volume(i, 8 + i * (17 + (volumes.size() < 3 ? 10 : 0)));

        frame.render();
    }
}