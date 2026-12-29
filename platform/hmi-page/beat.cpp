// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one thread that waits for the time of the next message and sends it
#include "platform/hmi-page/beat.hpp"
#include <time.h>

namespace hmi {
namespace {
enum { overdue_ms = 600 };

bool passed(const timespec& time) {
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec != time.tv_sec ? now.tv_sec > time.tv_sec : now.tv_nsec >= time.tv_nsec;
}
}

Beat::Beat(bmw::PluginApp& page, Work& work)
    : page_(page), work_(work), thread_(), next_(), running_(false), over_(false), working_(false), again_(false),
      owed_(false) {
    for (int i = 0; i < spare; ++i) messages_[i].beat = this;
    pthread_condattr_t steady;
    pthread_condattr_init(&steady);
    pthread_condattr_setclock(&steady, CLOCK_MONOTONIC);
    pthread_cond_init(&changed_, &steady);
    pthread_condattr_destroy(&steady);
    pthread_mutex_init(&mutex_, 0);
}

// under the mutex
void Beat::set(unsigned ms) {
    clock_gettime(CLOCK_MONOTONIC, &next_);
    next_.tv_sec += ms / 1000;
    next_.tv_nsec += ms % 1000 * 1000000;
    if (next_.tv_nsec >= 1000000000) {
        next_.tv_nsec -= 1000000000;
        ++next_.tv_sec;
    }
    pthread_cond_signal(&changed_);
}

bool Beat::start(unsigned first_ms) {
    set(first_ms);
    running_ = pthread_create(&thread_, 0, run, this) == 0;
    return running_;
}

void Beat::soon() {
    pthread_mutex_lock(&mutex_);
    if (working_) again_ = true;
    else if (!owed_) set(0);
    pthread_mutex_unlock(&mutex_);
}

bool Beat::stop() {
    pthread_mutex_lock(&mutex_);
    const bool join = running_, idle = !working_;
    running_ = false;
    over_ = true;
    pthread_cond_signal(&changed_);
    pthread_mutex_unlock(&mutex_);
    if (join) pthread_join(thread_, 0);
    return idle;
}

void* Beat::run(void* beat) {
    static_cast<Beat*>(beat)->wait_and_send();
    return 0;
}

// under the mutex, until the time has come or the end; a new time wakes it to look again
void Beat::wait() {
    while (!over_ && (working_ || !passed(next_))) {
        if (working_) pthread_cond_wait(&changed_, &mutex_);
        else pthread_cond_timedwait(&changed_, &mutex_, &next_);
    }
}

void Beat::wait_and_send() {
    pthread_mutex_lock(&mutex_);
    for (wait(); !over_; wait()) {
        Message* free = 0;
        for (int i = 0; i < spare; ++i) if (!messages_[i].sent) free = &messages_[i];
        owed_ = true;
        set(overdue_ms);
        if (!free) continue;
        free->sent = true;
        pthread_mutex_unlock(&mutex_);
        page_.post(free, 0);
        pthread_mutex_lock(&mutex_);
    }
    pthread_mutex_unlock(&mutex_);
}

// of two messages for the same work the later one finds it done
void Beat::arrived(Message& message) {
    pthread_mutex_lock(&mutex_);
    message.sent = false;
    const bool mine = owed_ && !over_;
    if (mine) {
        owed_ = again_ = false;
        working_ = true;
    }
    pthread_mutex_unlock(&mutex_);
    if (!mine) return;
    const unsigned next_ms = work_.beat();
    pthread_mutex_lock(&mutex_);
    working_ = false;
    set(again_ ? 0 : next_ms);
    pthread_mutex_unlock(&mutex_);
}
}
