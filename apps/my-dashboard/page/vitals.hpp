// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// engine speed, speed, torque and the two temperatures, as the car itself gives them
#ifndef APPS_MY_DASHBOARD_PAGE_VITALS_HPP
#define APPS_MY_DASHBOARD_PAGE_VITALS_HPP
#include "apps/my-dashboard/page/feeds.hpp"
#include "apps/my-dashboard/page/sample.hpp"

namespace dash {
class Vitals {
public:
    Vitals() : rpm_(), speed_(), torque_(), coolant_(), oil_(), turning_(0) {}

    void deliver(unsigned feed, const char* text, uint64_t ms) {
        if (feed == feed_rpm) rpm_.take(text, "RPMSpeed", 0, ms, 0, 9000, 1000);
        if (feed == feed_speed) speed_.take(text, "speedActual", 0, ms, 0, 400, 1000);
        if (feed == feed_torque) torque_.take(text, "torque", 0, ms, -999, 2000, 1000);
        if (feed != feed_temperature) return;
        coolant_.take(text, "temperature", "engine", ms, -40, 200, 1000);
        oil_.take(text, "temperature", "oil", ms, -40, 200, 1000);
    }

    // once per tick
    void follow(uint64_t now) {
        enum { quick_ms = 2200, slow_ms = 5000, engine_ms = 4000, turns = 500 };
        // the starter turns the engine slower than that
        const bool turning = recent(now, rpm_.stamp, engine_ms) && rpm_.value >= turns;
        if (!turning) turning_ = 0;
        else if (!turning_) turning_ = now;
        speed_.expire(now, quick_ms);
        torque_.expire(now, quick_ms);
        coolant_.expire(now, slow_ms);
        oil_.expire(now, slow_ms);
        rpm_shown_ = recent(now, rpm_.stamp, quick_ms) ? Value(rpm_.value) : Value();
    }

    // whether the engine has been running for some seconds
    bool running(uint64_t now) const { return turning_ && now - turning_ >= 5000; }

    Value rpm() const { return rpm_shown_; }
    Value speed() const { return speed_.get(); }
    Value torque() const { return torque_.get(); }
    Value coolant() const { return coolant_.get(); }
    Value oil() const { return oil_.get(); }

private:
    Sample rpm_, speed_, torque_, coolant_, oil_;
    Value rpm_shown_;
    uint64_t turning_;  // since when, 0 while it stands
};
}
#endif
