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

    wmd::Image bg(bg_xpm);
    wmd::clip_mask(bg);

    while (wmd::running()) {
        wmd::wait_events();

        wmd::new_frame();
        wmd::draw(bg, 0, 0);

        // TODO...

        wmd::render();
    }

    wmd::finalize();
}