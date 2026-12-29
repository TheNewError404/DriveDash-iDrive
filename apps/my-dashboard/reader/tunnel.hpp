// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the way to the DME through the car's MOST network: requests leave on a thread of their own, because sending can block
#ifndef APPS_MY_DASHBOARD_READER_TUNNEL_HPP
#define APPS_MY_DASHBOARD_READER_TUNNEL_HPP
#include "apps/my-dashboard/reader/ram.hpp"
#include "apps/my-dashboard/reader/session.hpp"
#include "platform/car-link/car-link.hpp"
#include "platform/exchange/held.hpp"
#include <signal.h>

namespace dme {
class Tunnel : private car::Listener {
public:
    Tunnel();
    // over is set from outside when the program is to end
    bool start(const volatile sig_atomic_t* over);
    // moves the session on; the next request needs a page that wants it
    Status poll(const Demand& demand, Record& record, Event& event);

private:
    // the connection's own thread
    void up(uint16_t address);
    void down();
    void directory(const std::vector<car::Device>& devices);
    void message(const car::Message& message);

    static void* send_all(void* tunnel);
    bool next(car::Message& request);
    void connected(long long now);
    void go_on(const Demand& demand, long long now);

    enum { rest_gap_ms = 400 };  // from one request to the next in the background

    car::Link link_;
    pthread_mutex_t mutex_;  // for everything below
    pthread_cond_t asked_;
    Session session_;
    const volatile sig_atomic_t* over_;
    unsigned dme_, own_;       // addresses, 0 while unknown
    long long connect_until_;  // when a connection that is not complete counts as failed
    long long rest_next_;      // when the next request in the background may leave
    bool rested_;              // the last demand came from the background
};
}
#endif
