#include "../../lib/wmdockapps.hh"

#include <cstdio>
#include <stdexcept>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "bg.xpm"
#pragma GCC diagnostic pop

class WDMSample : public WMDockApp {
    using WMDockApp::WMDockApp;

    char** xpm_background() const override { return bg_xpm; }
};

int main(int argc, char* argv[])
{
    WMDockOpts opts = {
        .instance_name = "wmdsample",
        .class_name = "WMDSample"
    };

    try {
        WDMSample(argc, argv, opts).run();
    } catch (std::exception& e) {
        fprintf(stderr, "error: %s\n", e.what());
        return EXIT_FAILURE;
    }
}