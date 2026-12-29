// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// a mutex that is held until the end of the block
#ifndef PLATFORM_EXCHANGE_HELD_HPP
#define PLATFORM_EXCHANGE_HELD_HPP
#include <pthread.h>

class Held {
public:
    explicit Held(pthread_mutex_t& mutex) : mutex_(mutex) { pthread_mutex_lock(&mutex_); }
    ~Held() { pthread_mutex_unlock(&mutex_); }

private:
    Held(const Held&);
    Held& operator=(const Held&);
    pthread_mutex_t& mutex_;
};
#endif
