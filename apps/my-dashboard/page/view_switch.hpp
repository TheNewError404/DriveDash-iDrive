// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// whether the maxima are shown: turned by the flag button on one thread and read by the page on another
#ifndef APPS_MY_DASHBOARD_PAGE_VIEW_SWITCH_HPP
#define APPS_MY_DASHBOARD_PAGE_VIEW_SWITCH_HPP
#include <pthread.h>

namespace dash {
class ViewSwitch {
public:
    ViewSwitch() : maxima_(false) { pthread_mutex_init(&lock_, 0); }

    bool maxima() {
        pthread_mutex_lock(&lock_);
        const bool maxima = maxima_;
        pthread_mutex_unlock(&lock_);
        return maxima;
    }
    void live() { set(false); }
    void toggle() { set(true); }

private:
    void set(bool turn) {
        pthread_mutex_lock(&lock_);
        maxima_ = turn && !maxima_;
        pthread_mutex_unlock(&lock_);
    }

    pthread_mutex_t lock_;
    bool maxima_;
};
}
#endif
