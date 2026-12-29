// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// keeps a page that brings iDrive down from doing it at every start
// while something is tried for the first time a mark is there; a start that finds the mark turns the page off
#ifndef PLATFORM_HMI_PAGE_TRIAL_HPP
#define PLATFORM_HMI_PAGE_TRIAL_HPP
#include "platform/hmi-page/files.hpp"
#include <sys/stat.h>

namespace hmi {
class Trial {
public:
    // before the page is made: whether it may be, with the reason in the log
    static bool may_start();

    Trial();
    // what an installation proves once: two minutes of running, and twenty seconds of drawing
    bool passed() const { return !starting_ && drawn_; }
    bool starting() const { return starting_; }

    void beat(uint64_t now);
    // before the first image of a visit; false when the mark cannot be written, and then nothing may be drawn
    bool before_drawing(uint64_t now);
    // the page is left, or iDrive ends it
    void left();

private:
    // an update changes the library under the running page, and must prove itself without this one's help
    bool same_library() const;
    void release();

    struct stat library_;
    bool known_, starting_, drawn_;
    unsigned failures_;
    uint64_t begun_, drawing_;  // since when; drawing_ is 0 while no drawing is tried
};
}
#endif
