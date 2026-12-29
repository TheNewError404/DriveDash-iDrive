// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the ignition's part of the panel: advance, a column for each cylinder's retard and the largest of them
#ifndef APPS_MY_DASHBOARD_PAGE_IGNITION_HPP
#define APPS_MY_DASHBOARD_PAGE_IGNITION_HPP
#include "apps/my-dashboard/page/records.hpp"

namespace dash {
// one segment for each degree of retard, none without a value
inline int bar_level(const Value& tenths) {
    return tenths.valid ? clamp((tenths.value + 5) / 10, 0, bar_levels) : 0;
}

// the maximum view shows the retard at full load only, and the fuel instead of the advance
inline void ignition(Models& m, const Readings& v, bool maxima) {
    const Value advance = v.advance.valid ? Value((v.advance.value + 1005) / 10 - 100) : v.advance;
    m.at(model_advance) = maxima ? small(img_fuel, false, v.ron, ron_low, ron_high)
                                 : small(img_advance, false, advance, -advance_low, advance_high);
    for (int i = 0; i < Readings::cylinders / 2; ++i) {
        const int left = bar_level(v.retard[2 * i]), right = bar_level(v.retard[2 * i + 1]);
        m.at(model_bars + i) = img_bars + left * (bar_levels + 1) + right;
    }
    m.at(model_retard) = small(img_retard, false, steps(worst(v), 5), 0, retard_steps);
}
}
#endif
