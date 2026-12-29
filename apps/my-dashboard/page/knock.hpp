// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the DME's superknock counters only grow: what they gain after the first reading of this head unit run
#ifndef APPS_MY_DASHBOARD_PAGE_KNOCK_HPP
#define APPS_MY_DASHBOARD_PAGE_KNOCK_HPP
#include "apps/my-dashboard/page/numbers.hpp"

namespace dash {
class Knock {
public:
    Knock() : total_(0), events_(0), known_(false) {}

    // whether there was a new one; a cleared memory starts lower again and counts on from there
    bool track(const Value& total) {
        if (!total.valid) return false;
        const bool more = known_ && total.value > total_;
        if (more) events_ += total.value - total_;
        total_ = total.value;
        known_ = true;
        return more;
    }

    int events() const { return events_; }

private:
    int total_, events_;
    bool known_;
};
}
#endif
