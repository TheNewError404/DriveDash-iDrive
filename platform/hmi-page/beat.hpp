// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// calls the page again and again on iDrive's own thread
// iDrive dates every message with the clock of day, and one that is set back leaves messages lying; so the time is
// kept here, and another message goes out when one does not arrive
#ifndef PLATFORM_HMI_PAGE_BEAT_HPP
#define PLATFORM_HMI_PAGE_BEAT_HPP
#include "platform/hmi-page/framework.hpp"
#include <pthread.h>
#include <stdint.h>

namespace hmi {
class Beat {
public:
    class Work {
    public:
        // returns the milliseconds until the next one
        virtual unsigned beat() = 0;

    protected:
        ~Work() {}
    };

    Beat(bmw::PluginApp& page, Work& work);
    bool start(unsigned first_ms);
    void soon();
    // after this no work begins; the object has to stay, because iDrive can still hold its messages
    // returns false when one is still under way on another thread
    bool stop();

private:
    class Message : public bmw::Runnable {
    public:
        Message() : beat(0), sent(false) {}
        void run() { beat->arrived(*this); }
        Beat* beat;
        bool sent;
    };

    enum { spare = 4 };
    static void* run(void* beat);
    void wait_and_send();
    void wait();
    void set(unsigned ms);
    void arrived(Message& message);

    bmw::PluginApp& page_;
    Work& work_;
    Message messages_[spare];
    pthread_t thread_;
    pthread_mutex_t mutex_;
    pthread_cond_t changed_;
    timespec next_;
    bool running_, over_;
    bool working_, again_;  // the work is being done, and is wanted once more right after
    bool owed_;             // a message is on its way, and its work not done yet
};
}
#endif
