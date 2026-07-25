#include <cstdio>

#include <wmdockapps.hh>
#include <statgrab.h>

int main(int argc, char* argv[])
{
    sg_init(0);

    wmd::CustomArgs args {
        { 'w', "wait", "Wait time between frames, in milliseconds (default: 800)", wmd::ArgType::Integer },
    };
    wmd::WMDockApp app(argc, argv, args, "wmdcpumem", "Dock app that displays CPU and RAM usage.");

    int wait = app.option_i("wait").value_or(800);

    app.draw_panel_to_mask(3, 3, 58, 58);

    size_t sz;
    sg_host_info* info = sg_get_host_info(&sz);

    std::vector<double> cpu_usage;

    while (wmd::Frame frame = app.next_frame(std::chrono::milliseconds{wait})) {

        sg_cpu_percents* cpu = sg_get_cpu_percents(&sz);
        sg_mem_stats* mem = sg_get_mem_stats(&sz);
        double used_mem = (1.0 - ((double) mem->free / (double) mem->total));

        cpu_usage.emplace(cpu_usage.begin(), (100.0 - cpu->idle) / 100.0);
        while (cpu_usage.size() > 49)
            cpu_usage.pop_back();

        // panel
        frame.panel(3, 3, 58, 58);
        frame.text(app.font_small(), 8, 10, "RAM");
        frame.text(app.font_small(), 8, 23, "CPU(%d)", info->ncpus);
        frame.draw_line({}, 8, 19, 56, 19);

        // ram
        frame.draw_rectangle({}, 28, 11, 26 * used_mem, 3, true);
        frame.draw_rectangle({}, 26, 9, 30, 6);

        // cpu
        frame.graph(8, 31, 49, 25, wmd::Direction::HorizontalInv, [](size_t n, void const* data) -> wmd::GraphLine {
            auto const* cpu_usage_ = (std::vector<double> const *) data;
            if (n >= cpu_usage_->size())
                return wmd::GraphSegment { 0.0, 0.0, {} };
            return std::vector<wmd::GraphSegment> {
                wmd::GraphSegment {cpu_usage_->at(n) - 0.04, cpu_usage_->at(n), wmd::LCDColor::On },
                wmd::GraphSegment {0.0, cpu_usage_->at(n) - 0.04, wmd::LCDColor::Dim },
            };
        }, &cpu_usage);
        frame.draw_line({}, 8, 31+25, 8+49, 31+25);

        frame.render();
    }

    sg_shutdown();
}