#include "../../lib/wmdockapps.hh"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
#include "bg.xpm"
#pragma GCC diagnostic pop

int main(int argc, char* argv[])
{
    wmd::init(argc, argv, "wmdsample", "WMDSample");

    wmd::Image bg(bg_xpm);

    // wmd::transparency_mask(bg_xpm);
    wmd::transparency_panel(3, 3, 58, 58);

    while (wmd::running()) {
        wmd::wait_events();

        wmd::new_frame();
        // wmd::draw(bg, 0, 0);
        wmd::panel(3, 3, 58, 58, wmd::Panel::Error);

        // TODO...

        wmd::render();
    }

    wmd::finalize();
}