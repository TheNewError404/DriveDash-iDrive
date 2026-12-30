// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the program that runs beside the page
#ifndef PLATFORM_HMI_PAGE_HELPER_HPP
#define PLATFORM_HMI_PAGE_HELPER_HPP
#include <stdint.h>
#include <sys/types.h>

namespace hmi {
// starts a program apart from iDrive, with what it says added to a file; below 1 when it does not start
pid_t launch(const char* path, const char* output);
bool alive(pid_t);

class Helper {
public:
    explicit Helper(const char* path) : path_(path), last_(0), earlier_(0), started_(0) {}

    // starts it when none runs, but not without end
    void keep(uint64_t now) {
        enum { again_ms = 60000 };
        if (!running() && (!started_ || now - started_ >= again_ms)) start(now);
    }
    // one more copy: it takes over from one that is about to end, and ends itself when that stays
    void start(uint64_t now);

private:
    bool running() const;

    const char* const path_;
    pid_t last_, earlier_;
    uint64_t started_;
};
}
#endif
