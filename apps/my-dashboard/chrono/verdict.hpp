// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// whether a timed interval may become a record, and which one of a run is shown large
#ifndef APPS_MY_DASHBOARD_CHRONO_VERDICT_HPP
#define APPS_MY_DASHBOARD_CHRONO_VERDICT_HPP
#include "apps/my-dashboard/chrono/book.hpp"

namespace chrono {
// km/h between the start of the run and of the interval, and tenths of a percent
enum { pull_lead = 10, stop_lead = 5, slope_limit = 15 };

// began: the speed at the start of the run
inline Verdict judge(int i, float began, int slope) {
    const float from = span(i).from;
    const bool pull = !stops(i);
    if (from > 0 && (pull ? from - began < pull_lead : began - from < stop_lead)) return short_lead;
    if (slope == none) return no_slope;
    return (pull ? slope < -slope_limit : slope > slope_limit) ? steep : fine;
}

// a pull's interval that ends sooner, a braking's that begins sooner
inline bool nearer(int a, int b) { return stops(a) ? span(a).from > span(b).from : span(a).to < span(b).to; }

// one that counts, then the wider one
inline int worth(int i, int verdict) { return i < 0 ? -1 : (verdict == fine ? 1000 : 0) + width(i); }
// against the best run at the same speed: hundredths of a second or tenths of a metre, less is better
struct Gap {
    bool known;
    int value;
    Gap() : known(false), value(0) {}
};

}
#endif
