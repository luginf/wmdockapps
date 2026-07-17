#ifndef WMDOCKAPPS_FRAME_HH
#define WMDOCKAPPS_FRAME_HH

#include "wmdockapps.hh"

#include <unordered_set>

namespace wmd {

struct Frame::priv {
    WMDockApp*                      app;
    bool                            running = true;
    std::unordered_set<std::string> ids_with_events;    // list of ids that had some event

    bool add_id(std::string const& id, int x, int y, int w, int h) const;
};

}

#endif //WMDOCKAPPS_FRAME_HH
