// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the car's own pedals and gear, and its G sensor
#ifndef APPS_MY_DASHBOARD_PAGE_MOTION_HPP
#define APPS_MY_DASHBOARD_PAGE_MOTION_HPP
#include "apps/my-dashboard/page/feeds.hpp"
#include "apps/my-dashboard/page/sample.hpp"
#include <stdlib.h>

namespace dash {
class Motion {
public:
    Motion() { clear(); }
    void clear() { memset(samples_, 0, sizeof samples_); }

    void deliver(unsigned feed, const char* text, uint64_t ms) {
        const int most_mm_s2 = 2 * 9807;
        if (feed == feed_acceleration) {
            samples_[lateral_g].take(text, "acceleration", "lateral", ms, -most_mm_s2, most_mm_s2, 1);
            samples_[long_g].take(text, "acceleration", "longitudinal", ms, -most_mm_s2, most_mm_s2, 1);
        }
        if (feed == feed_pedal) samples_[throttle_pct].take(text, "acceleratorPedal", "position", ms, 0, 100, 1000);
        if (feed == feed_brake) samples_[brake_on].take(text, "brakeContact", 0, ms, -1000, 1000, 1000);
        if (feed == feed_gear) samples_[gear_code].take(text, "gear", 0, ms, 0, 16, 1000);
    }

    // the car sends changes and answers when asked, so a steady value stays
    void expire(uint64_t now) {
        for (int i = 0; i < sample_count; ++i) samples_[i].expire(now, 5000);
    }

    // signed thousandths of g: positive to the right, and positive while accelerating
    Value lateral() const { return gravity(samples_[lateral_g]); }
    Value longitudinal() const { return gravity(samples_[long_g]); }
    Value throttle() const { return samples_[throttle_pct].get(); }
    Value brake() const { return samples_[brake_on].stamp ? Value(samples_[brake_on].value != 0 ? 1 : 0) : Value(); }

    // CDS: 1 is N, 2 reverse, 3 park and 5 to 12 the gears 1 to 8; anything else is not shown
    unsigned gear() const {
        if (!samples_[gear_code].stamp) return gear_none;
        const int code = samples_[gear_code].value;
        if (code >= 1 && code <= 3) return gear_neutral + code - 1;
        return code >= 5 && code <= 12 ? gear_first + code - 5 : gear_none;
    }

private:
    enum { lateral_g, long_g, throttle_pct, brake_on, gear_code, sample_count };

    static Value gravity(const Sample& s) {
        const int gravity_mm_s2 = 9807;
        if (!s.stamp) return Value();
        const int magnitude = (abs(s.value) * 1000 + gravity_mm_s2 / 2) / gravity_mm_s2;
        return Value(s.value < 0 ? -magnitude : magnitude);
    }

    Sample samples_[sample_count];
};
}
#endif
