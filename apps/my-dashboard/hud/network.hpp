// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the link to the MOST: sends the director's orders, collects the cluster's answers, the engine speed and the gear
#ifndef APPS_MY_DASHBOARD_HUD_NETWORK_HPP
#define APPS_MY_DASHBOARD_HUD_NETWORK_HPP
#include "director.hpp"
#include "platform/car-link/car-link.hpp"
#include <deque>
#include <pthread.h>
#include <stdint.h>
#include <vector>

namespace hud {
class Network : public Output, private car::Listener {
public:
    Network() : link_(*this), own_(0), up_(false), stopped_(0), written_(false), revs_(-1), revs_at_(0), gear_('-'),
             night_(false), car_(0), asked_(0) { pthread_mutex_init(&lock_, NULL); }

    bool start(const char* name);
    unsigned address() const { return own_; }

    bool send(const Order& o);

    // day or night: the car sends it rarely, so it is asked for; reading only
    void ask_night(uint64_t now);

    void report(const char* what, int a, int b);
    bool written();

    int stop_android();

    void collect(std::deque<Message>& place);

    // zero stays zero when the car stops repeating it; other values expire after two seconds
    Car car_now();

private:
    // the exit code, or -1
    static int shell(const char* line);

    enum { get = 1, any_tag = 0xFFFF };

    static car::Message request(unsigned a, unsigned block, unsigned function, unsigned op);

    // from here to message the MOST thread calls: it only puts things aside
    void up(uint16_t address) {
        own_ = address;
        up_ = true;
    }
    void down() { up_ = false; }

    // who answers for the car's block, from the list of devices
    void directory(const std::vector<car::Device>& all);

    void message(const car::Message& m);

    // compared with the dashboard on two real drives: always the same gear, engine speed within 2 rpm
    void car_says(const car::Message& m);

    car::Link link_;
    volatile unsigned own_;
    volatile bool up_;
    pthread_mutex_t lock_;
    std::deque<Message> messages_;
    int stopped_;
    bool written_;
    int revs_;
    uint64_t revs_at_;
    char gear_;
    bool night_;
    volatile unsigned car_;
    uint64_t asked_;
};
}
#endif
