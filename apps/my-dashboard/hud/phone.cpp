// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// reads the files of Android Auto
#include "phone.hpp"
#include <string.h>

namespace hud {
const Step* Phone::step(uint64_t now) {
    if (now >= next_) {
        next_ = now + every_ms;
        look(now);
    }
    return guiding_ && changed_ && now < changed_ + valid_ms ? &step_ : 0;
}

void Phone::look(uint64_t now) {
    char text[1200], phase[300];
    if (!load("/fs/ram3/nbt-aa-native/nav.state", text, sizeof text)) before_[0] = 0;
    else if (strcmp(text, before_)) {
        // the first read may be a file left from before
        if (before_[0]) changed_ = now;
        strcpy(before_, text);
        guiding_ = parse_step(text, step_);
    }
    const bool runs = load("/fs/ram3/nbt-aa-state", phase, sizeof phase) && strstr(phase, "state=running");
    if (!before_[0] || !runs) changed_ = 0;
}

bool Phone::load(const char* name, char* text, size_t room) {
    const int fd = open(name, O_RDONLY);
    const ssize_t n = fd < 0 ? 0 : read(fd, text, room - 1);
    if (fd >= 0) close(fd);
    text[n > 0 ? n : 0] = 0;
    return n > 0;
}
}
