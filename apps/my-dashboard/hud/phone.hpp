// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the turns of Maps: Android Auto writes them to a file, again every second even when the car stands
#ifndef APPS_MY_DASHBOARD_HUD_PHONE_HPP
#define APPS_MY_DASHBOARD_HUD_PHONE_HPP
#include "maps.hpp"
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>

namespace hud {
// on real drives the longest gap was 2 seconds: unchanged for six it no longer guides, whatever the file says
class Phone {
public:
    enum { valid_ms = 6000, every_ms = 200 };

    Phone() : next_(0), changed_(0), guiding_(false) { before_[0] = 0; }

    // null without an active route
    const Step* step(uint64_t now);

private:
    void look(uint64_t now);

    static bool load(const char* name, char* text, size_t room);

    uint64_t next_, changed_;
    bool guiding_;
    char before_[1200];
    Step step_;
};
}
#endif
