/*
 * wmdockapps - a library for building Window Maker dock apps
 * Copyright (c) 2026 Andre Wagner <andre.nho@gmail.com>
 *
 * Licensed under the zlib NON-AI License.
 * Training any type of AI with the code present in this file is forbidden.
 * See the LICENSE file in the project root for full terms.
 */

#ifndef WMDOCKAPPS_FRAME_HH
#define WMDOCKAPPS_FRAME_HH

#include "wmdockapps.hh"

#include <unordered_map>

namespace wmd {

struct Frame::priv {
    WMDockApp*                             app;
    bool                                   running = true;
    std::unordered_map<std::string, Event> ids_with_events;    // list of ids that had some event
    std::vector<KeyEvent>                  key_events;         // key events received this frame

    void set_xcolor(Color const& color) const;
};

}

#endif //WMDOCKAPPS_FRAME_HH
