// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the page beside the dashboard, Chrono, with the pictures it draws
#ifndef APPS_MY_DASHBOARD_PAGE_FURTHER_HPP
#define APPS_MY_DASHBOARD_PAGE_FURTHER_HPP
#include "apps/my-dashboard/page/stopwatch.hpp"

namespace dash {
class Further {
public:
    Further() : stopwatch_(pictures_) {}

    void attach(hmi::Page& page) { stopwatch_.attach(page); }
    void refresh() { stopwatch_.refresh(); }
    void boxes(bmw::PluginApp& page) { stopwatch_.show_box(page); }
    void close() { pictures_.close(); }

    void speed(uint64_t ms, int kmh) { stopwatch_.speed(ms, kmh); }
    // what it keeps up on every page
    void follow(const Trip& trip, const Readings& live) { stopwatch_.follow(trip, live); }

    void enter(unsigned state) {
        if (state == chrono_state) stopwatch_.enter();
    }
    void show() { stopwatch_.show(); }
    void paint(bmw::PluginApp& page) {
        stopwatch_.paint(page);
        pictures_.paint(page);
    }
    void leave() { pictures_.leave(); }

private:
    Pictures pictures_;
    Stopwatch stopwatch_;
};
}
#endif
