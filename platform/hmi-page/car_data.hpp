// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the car's own data as iDrive passes them on: messages at every change, and questions about what stays quiet
#ifndef PLATFORM_HMI_PAGE_CAR_DATA_HPP
#define PLATFORM_HMI_PAGE_CAR_DATA_HPP
#include "platform/hmi-page/framework.hpp"
#include "platform/hmi-page/screen.hpp"
#include <pthread.h>

namespace hmi {
class CarData {
public:
    CarData(bmw::PluginApp& page, const Layout& layout, Screen& screen, pthread_mutex_t& lock);

    // on the page's beat, without its lock
    void subscribe();
    void ask(uint64_t now);
    // under the lock: whether messages count now, and what never came
    void listen(bool on) { listening_ = on; }
    void ask_all();
    void report_silent();

private:
    struct Line {
        CarData* data;
        unsigned feed, missed;
        uint64_t heard, asked;  // asked is 0 while no answer is awaited
        bool late;              // the next message answers a question that was given up
        bool known;
    };
    static bool receive(void* line, const bmw::WideText& text);
    void take(Line& line, const char* text);
    bool due(Line& line, uint64_t now);

    bmw::PluginApp& page_;
    const Layout& layout_;
    Screen& screen_;
    pthread_mutex_t& lock_;
    Line lines_[most_feeds];
    bool subscribed_, listening_;
};
}
#endif
