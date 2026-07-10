#include "../../lib/wmdockapps.hh"

#include <cstdio>
#include <stdexcept>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "bg.xpm"
#pragma GCC diagnostic pop

int main(int argc, char* argv[])
{
    wmd::init(argc, argv, "wmdsample", "WMDSample");
    wmd::set_background(bg_xpm);

    while (wmd::running()) {
        wmd::wait_events();

        wmd::new_frame();

        // TODO...

        wmd::render();
    }

    wmd::finalize();

    /*
    WMDockOpts opts = {
        .instance_name = "wmdsample",
        .class_name = "WMDSample"
    };

    try {
        WMDockApp app(argc, argv, opts);
        app.add<WMDockImage>(bg_xpm);
        app.run();
    } catch (std::exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return EXIT_FAILURE;
    }
     */
}