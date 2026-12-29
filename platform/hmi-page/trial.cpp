// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the marks of a first start and of a first drawing
#include "platform/hmi-page/trial.hpp"
#include <fcntl.h>
#include <unistd.h>

namespace hmi {
namespace {
enum { start_ms = 120000, drawing_ms = 20000, tries = 3 };

bool refuse(const char* why) {
    note(why);
    return false;
}

// off until the next installation
bool turn_off(const char* why) {
    if (!put_mark(files.disabled)) note("the page could not be turned off");
    return refuse(why);
}

// in the memory of the head unit's kernel, so it is gone after a restart; one more there means that only iDrive's
// program was started again
bool claim_start() {
    const int fd = open(files.loaded, O_WRONLY | O_CREAT | O_EXCL, 0644);
    return fd >= 0 && close(fd) == 0;
}
}

bool Trial::may_start() {
    for (int i = 0; i < 2; ++i)
        if (there(files.off_switch[i])) return refuse("not started: switched off by the USB stick");
    if (there(files.disabled)) return refuse("not started: turned off earlier");
    if (!there(files.armed)) return refuse("not started: not completely installed");
    if (there(files.loaded)) return turn_off("turned off: iDrive's program restarted while the page was in it");
    if (there(files.attempt)) return turn_off("turned off: the last first try did not come to its end");
    const bool proven = there(files.proven);
    if (!proven && !put_mark(files.attempt)) return refuse("not started: the trial cannot be marked");
    if (!claim_start()) {
        if (!proven) drop_mark(files.attempt);
        return refuse("not started: the start cannot be marked");
    }
    note(proven ? "started" : "started, trial begins");
    return true;
}

Trial::Trial()
    : library_(), known_(stat(files.library, &library_) == 0), starting_(!there(files.proven)),
      drawn_(there(files.displayed)), failures_(0), begun_(now_ms()), drawing_(0) {}

bool Trial::same_library() const {
    struct stat now;
    return known_ && stat(files.library, &now) == 0 && now.st_ino == library_.st_ino &&
           now.st_mtime == library_.st_mtime && now.st_size == library_.st_size;
}

// the mark goes once neither of the two is being tried
void Trial::release() {
    if (!starting_ && !drawing_ && same_library()) drop_mark(files.attempt);
}

void Trial::beat(uint64_t now) {
    if (starting_ && now - begun_ >= start_ms) {
        const bool written = !same_library() || put_mark(files.proven);
        // without its proof the next start is a trial again; the mark of this one has to go all the same
        if (written || ++failures_ >= tries) {
            starting_ = false;
            note(written ? "the start is proven" : "the start's proof cannot be written");
            release();
        }
    }
    if (drawing_ && now - drawing_ >= drawing_ms) {
        drawn_ = same_library() && put_mark(files.displayed);
        note(drawn_ ? "the drawing is proven" : "the drawing's proof was not written");
        drawing_ = 0;
        release();
    }
}

bool Trial::before_drawing(uint64_t now) {
    if (drawn_ || drawing_ || !same_library()) return true;
    if (!there(files.attempt) && !put_mark(files.attempt)) return false;
    note("drawing, trial begins");
    drawing_ = now;
    return true;
}

void Trial::left() {
    if (!drawing_) return;
    drawing_ = 0;
    release();
}
}
