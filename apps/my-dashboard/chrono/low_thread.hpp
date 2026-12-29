// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// a thread that runs when the head unit has nothing more urgent to do
#ifndef APPS_MY_DASHBOARD_CHRONO_LOW_THREAD_HPP
#define APPS_MY_DASHBOARD_CHRONO_LOW_THREAD_HPP
#include <pthread.h>
#include <string.h>

namespace chrono {
// QNX programs usually have 10
enum { low_priority = 7, usual_priority = 10 };

// of the thread that calls it: the usual one while someone waits for its work, as after a start of the head unit,
// which has much else to do then
inline void give_priority(bool awaited) {
    sched_param param;
    memset(&param, 0, sizeof param);
    param.sched_priority = awaited ? usual_priority : low_priority;
    pthread_setschedparam(pthread_self(), SCHED_RR, &param);
}

inline bool start_low(pthread_t& thread, void* (*run)(void*), void* object) {
    enum { stack_bytes = 128 * 1024 };
    pthread_attr_t attr;
    sched_param param;
    memset(&param, 0, sizeof param);
    param.sched_priority = low_priority;
    pthread_attr_init(&attr);
    pthread_attr_setinheritsched(&attr, PTHREAD_EXPLICIT_SCHED);
    pthread_attr_setschedpolicy(&attr, SCHED_RR);
    pthread_attr_setschedparam(&attr, &param);
    pthread_attr_setstacksize(&attr, stack_bytes);
    const bool ok = pthread_create(&thread, &attr, run, object) == 0;
    pthread_attr_destroy(&attr);
    return ok;
}
}
#endif
