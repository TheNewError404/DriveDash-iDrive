// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// when a pull or a braking begins and ends by itself, from the pedals and the deceleration
#ifndef APPS_MY_DASHBOARD_CHRONO_STARTER_HPP
#define APPS_MY_DASHBOARD_CHRONO_STARTER_HPP
#include "apps/my-dashboard/chrono/spans.hpp"

namespace chrono {
class Starter {
public:
    Starter() { clear(); }

    void clear() {
        press_ = dig_ = lift_ = ease_ = pedal_ = began_ = 0;
        spent_ = false;
        mode_ = idle;
    }

    Mode mode() const { return mode_; }
    unsigned began() const { return began_; }  // when the pedal went down, a little before it was certain

    void step(const Moment& m) {
        const bool brake = m.brake > 0;
        // one braking per press of the pedal
        spent_ = spent_ && brake;
        hold(press_, m.gas >= gas_on && !brake, m.ms);
        hold(dig_, brake && !spent_ && m.along != none && m.along <= -stop_g, m.ms);
        hold(lift_, m.gas < gas_off, m.ms);
        hold(ease_, m.along == none || m.along > -ease_g, m.ms);
        hold(pedal_, brake, m.ms);
        if (mode_ == pulling && (brake || lasts(lift_, m.ms, lift_ms))) mode_ = idle;
        if (mode_ == braking && (!brake || m.kmh == 0 || lasts(ease_, m.ms, ease_ms))) {
            mode_ = idle;
            dig_ = 0;
            spent_ = brake;
        }
        if (mode_ == idle && lasts(press_, m.ms, press_ms)) start(pulling, press_);
        if (mode_ == idle && lasts(dig_, m.ms, dig_ms)) start(braking, pedal_);
    }

private:
    // percent of the pedal, thousandths of g and how long each has to last
    enum { gas_on = 80, press_ms = 300, gas_off = 60, lift_ms = 500, stop_g = 450, dig_ms = 200, ease_g = 150,
           ease_ms = 800 };

    static void hold(unsigned& since, bool now, unsigned ms) {
        if (!now) since = 0;
        else if (!since) since = ms;
    }
    static bool lasts(unsigned since, unsigned ms, unsigned long_ms) { return since && ms - since >= long_ms; }

    void start(Mode mode, unsigned since) {
        mode_ = mode;
        began_ = since;
    }

    unsigned press_, dig_, lift_, ease_, pedal_, began_;  // since when each holds, 0 when it does not
    bool spent_;
    Mode mode_;
};
}
#endif
