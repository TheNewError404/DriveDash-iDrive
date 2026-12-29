// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one value of the car's own data and when it came
#ifndef APPS_MY_DASHBOARD_PAGE_SAMPLE_HPP
#define APPS_MY_DASHBOARD_PAGE_SAMPLE_HPP
#include "apps/my-dashboard/page/numbers.hpp"
#include "platform/exchange/exchange.hpp"
#include "platform/hmi-page/message.hpp"

namespace dash {
struct Sample {
    int value;
    uint64_t stamp;  // 0 without a value

    // step turns thousandths into the kept unit; there is no text when the message was of no use
    void take(const char* text, const char* key, const char* member, uint64_t ms, int low, int high, int step) {
        int raw;
        stamp = 0;
        if (!hmi::number_in(text, key, member, raw)) return;
        if (raw < low * step || raw > high * step) return;
        value = raw / step;
        stamp = ms;
    }

    void expire(uint64_t now, unsigned lasts_ms) {
        if (!recent(now, stamp, lasts_ms)) stamp = 0;
    }
    Value get() const { return stamp ? Value(value) : Value(); }
};
}
#endif
