// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// which page is shown, and what one beat does
#include "platform/hmi-page/page.hpp"
#include <stdio.h>
#include <string.h>

namespace hmi {
namespace {
enum { first_beat_ms = 1000, look_ms = 2000 };
// iDrive has much to do right after its start
enum { data_after_ms = 3000, rest_after_ms = 60000, silent_after_ms = 10000 };
}

Page::Page(bmw::IDispatcher& dispatcher, const char* name, const bmw::Bundle& parameters, const bmw::Bundle& settings,
           const Layout& layout, Screen& screen)
    : PluginApp(dispatcher, bmw::Text(name), parameters, settings), layout_(layout), screen_(screen),
      beat_(*this, *this), trial_(), notice_(*this, beat_, trial_.starting(), now_ms()),
      data_(*this, layout, screen, lock_), helper_(layout.program), turns_(), wanted_(), on_(), created_(now_ms()),
      entered_(0), drew_(0), images_(), tries_(0), faults_(0), drawing_(live),
      closing_(false), drawn_(false), resting_(false) {
    pthread_mutex_init(&lock_, 0);
    screen_.empty(images_);
    for (unsigned i = 0; i < most_states && layout_.states[i]; ++i) {
        turns_[i].page = this;
        turns_[i].state = layout_.states[i];
        const bmw::Handler turn = {&turns_[i], turned};
        addHandler(layout_.states[i], 1, turn);
    }
}

bool Page::begin() { return start() && beat_.start(first_beat_ms); }

void Page::end() {
    pthread_mutex_lock(&lock_);
    closing_ = true;
    data_.listen(false);
    pthread_mutex_unlock(&lock_);
    if (beat_.stop() && on_.state) leave();
    stop();
}

// on a thread of iDrive's; when one page follows another, either of the two can be told first
bool Page::turned(void* object, const bmw::Parcel& parcel) {
    const Turn& turn = *static_cast<Turn*>(object);
    Page& page = *turn.page;
    bool shown = false;
    if (!parcel.readBool(shown)) return false;
    pthread_mutex_lock(&page.lock_);
    if (shown) {
        page.wanted_.state = turn.state;
        ++page.wanted_.visit;
    } else if (page.wanted_.state == turn.state) page.wanted_.state = 0;
    pthread_mutex_unlock(&page.lock_);
    page.beat_.soon();
    return true;
}

Page::Shown Page::wanted() {
    static const Shown none = Shown();
    pthread_mutex_lock(&lock_);
    const Shown now = closing_ ? none : wanted_;
    pthread_mutex_unlock(&lock_);
    return now;
}

unsigned Page::beat() {
    const uint64_t now = now_ms();
    const Shown next = wanted();
    if (next.state != on_.state || (next.state && next.visit != on_.visit)) {
        if (on_.state) leave();
        if (next.state) enter(next);
    }
    trial_.beat(now);
    screen_.boxes(*this);
    const bool behind = !on_.state && trial_.passed() && now - created_ >= rest_after_ms;
    pthread_mutex_lock(&lock_);
    data_.listen(!closing_ && (on_.state || behind));
    pthread_mutex_unlock(&lock_);
    unsigned next_ms = look_ms;
    if (on_.state) {
        draw(now);
        next_ms = layout_.tick_ms;
    } else if (behind && rest(now)) next_ms = layout_.tick_ms;
    if ((on_.state || behind) && now - created_ >= data_after_ms) {
        data_.subscribe();
        if (on_.state || resting_) data_.ask(now);
    }
    const unsigned notice_ms = notice_.beat(now);
    return notice_ms && notice_ms < next_ms ? notice_ms : next_ms;
}

void Page::enter(const Shown& next) {
    char line[40];
    snprintf(line, sizeof line, "page %u shown", next.state);
    note(line);
    on_ = next;
    entered_ = now_ms();
    drew_ = 0;
    tries_ = 0;
    drawn_ = false;
    drawing_ = faults_ < most_faults ? live : given_up;
    pthread_mutex_lock(&lock_);
    if (resting_) screen_.rest_ends();
    resting_ = false;
    data_.ask_all();
    screen_.enter(on_.state);
    pthread_mutex_unlock(&lock_);
}

void Page::leave() {
    pthread_mutex_lock(&lock_);
    screen_.leave();
    if (now_ms() - entered_ >= silent_after_ms) data_.report_silent();
    pthread_mutex_unlock(&lock_);
    trial_.left();
    on_ = Shown();
    note("page left");
}
}
