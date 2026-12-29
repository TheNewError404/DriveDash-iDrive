// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// turns Chrono off, and leaves the dashboard on, when iDrive restarted in the first seconds of pictures
#ifndef APPS_MY_DASHBOARD_PAGE_PICTURE_TRIAL_HPP
#define APPS_MY_DASHBOARD_PAGE_PICTURE_TRIAL_HPP
#include "apps/my-dashboard/event_files.h"
#include "platform/hmi-page/files.hpp"
#include <sys/stat.h>

namespace dash {
// a mark counts for the library that was there when it was made
inline bool newer(const char* path, const char* than) {
    struct stat a, b;
    return stat(path, &a) == 0 && stat(than, &b) == 0 && a.st_mtime >= b.st_mtime;
}

class PictureTrial {
public:
    PictureTrial() : since_(0), refused_(false), proven_(newer(CHRONO_PROVEN, hmi::files.library)),
                     off_(newer(CHRONO_OFF, hmi::files.library)) {}

    // to be called before the page's own guard: when only the iDrive's programs restarted, the pictures were the cause;
    // after a start of the whole head unit the driver may have turned it off, so that is forgiven once
    static void settle() {
        const char* const library = hmi::files.library;
        if (!newer(CHRONO_TRIAL, library)) return;
        const bool restarted = hmi::there(hmi::files.loaded);
        const bool last = restarted || newer(CHRONO_AGAIN, library);
        const bool marked = last ? hmi::put_mark(CHRONO_OFF) : hmi::put_mark(CHRONO_AGAIN);
        hmi::note(last ? "chrono: pictures were cut short; off" : "chrono: pictures were cut short; once more");
        if (!marked) return;
        // the pictures are to blame, not the start
        hmi::drop_mark(CHRONO_TRIAL);
        hmi::drop_mark(hmi::files.loaded);
        hmi::drop_mark(hmi::files.attempt);
    }

    bool off() const { return off_; }

    // before each picture; false when the mark cannot be written
    bool begin(uint64_t now) {
        if (proven_ || since_) return true;
        if (refused_) return false;
        refused_ = !hmi::put_mark(CHRONO_TRIAL);
        if (refused_) return false;
        since_ = now;
        return true;
    }

    // after each picture that was accepted
    void accepted(uint64_t now) {
        enum { proof_ms = 20000 };
        if (proven_ || !since_ || now < since_ + proof_ms) return;
        proven_ = hmi::put_mark(CHRONO_PROVEN);
        hmi::note(proven_ ? "chrono: pictures proven" : "chrono: proof not written");
        end();
    }

    // the page is left
    void end() {
        refused_ = false;
        if (!since_) return;
        hmi::drop_mark(CHRONO_TRIAL);
        since_ = 0;
    }

private:
    uint64_t since_;  // when the trial began, 0 without one
    bool refused_;    // by the disk, in this visit
    bool proven_;
    const bool off_;
};
}
#endif
