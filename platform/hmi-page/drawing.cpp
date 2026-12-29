// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the images of the page that is shown, and the work behind other pages
#include "platform/hmi-page/page.hpp"
#include <stdio.h>

namespace hmi {
namespace {
enum { most_tries = 3, pause_ms = 1000 };
}

void Page::draw(uint64_t now) {
    if (drew_ && now - drew_ >= pause_ms) {
        char line[64];
        snprintf(line, sizeof line, "iDrive stood still for %u ms", unsigned(now - drew_));
        note(line);
    }
    drew_ = now;
    if (drawing_ == given_up) return;
    const bool first = on_.state == layout_.states[0];
    if (first && !trial_.before_drawing(now)) return refused();
    unsigned images[most_images];
    pthread_mutex_lock(&lock_);
    // a message can have come since the beat began, and none may be newer than the tick
    screen_.tick(now_ms(), first ? images : 0);
    if (drawing_ == clearing) screen_.empty(images);
    pthread_mutex_unlock(&lock_);
    if (!first) screen_.paint(*this);
    else if (!show(images)) return refused();
    if (drawing_ == clearing) {
        drawing_ = given_up;
        return;
    }
    // the program comes after the first picture, so a slow start does not hold that up
    if (!drawn_) {
        drawn_ = true;
        note("first picture drawn");
        helper_.start(now);
    } else helper_.keep(now);
}

// only what has changed; iDrive can turn to another page in the middle of it
bool Page::show(const unsigned* images) {
    for (unsigned i = 0; i < layout_.image_count; ++i) {
        if (images[i] == images_[i]) continue;
        if (wanted().state != on_.state) return true;
        images_[i] = updateModel(layout_.first_image + i, bmw::ImageID(images[i])) ? images[i] : 0;
        if (!images_[i]) return false;
    }
    return true;
}

// rather an empty page than old numbers: a few tries to clear it, then nothing until the page is opened again
void Page::refused() {
    if (drawing_ == live) {
        ++faults_;
        note("drawing failed, the page is cleared");
    }
    drawing_ = tries_++ < most_tries ? clearing : given_up;
}

bool Page::rest(uint64_t now) {
    pthread_mutex_lock(&lock_);
    const bool works = screen_.rest(now_ms());
    if (!works && resting_) screen_.rest_ends();
    pthread_mutex_unlock(&lock_);
    if (works != resting_) note(works ? "goes on behind other pages" : "nothing to do behind other pages");
    resting_ = works;
    if (works) helper_.keep(now);
    return works;
}
}
