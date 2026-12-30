// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what goes on from tick to tick with or without a panel: the values, the maxima, the alarms and the event register
#ifndef APPS_MY_DASHBOARD_PAGE_TRIP_HPP
#define APPS_MY_DASHBOARD_PAGE_TRIP_HPP
#include "apps/my-dashboard/page/alarms.hpp"
#include "apps/my-dashboard/page/events.hpp"
#include "apps/my-dashboard/page/knock.hpp"
#include "apps/my-dashboard/page/live.hpp"
#include "apps/my-dashboard/page/motion.hpp"
#include "apps/my-dashboard/page/share.hpp"

namespace dash {
class Trip {
public:
    Trip() : now_(0), pressed_(false) {}

    // to the time of this tick; after a gap nothing earlier counts. track: the driver chose that mode for full load
    void advance(uint64_t now, Demand demand, bool track) {
        if (!recent(now, now_, 3000)) {
            motion.clear();
            dme.clear();
            judge_.clear();
            alarms.clear();
            pressed_ = false;
        }
        now_ = now;
        vitals.follow(now);
        motion.expire(now);
        dme.tick(now, !pressed_ ? dme::pace_usual : track ? dme::pace_track : dme::pace_load, demand);
    }

    Judged follow(const Readings& live) {
        const Judged judged = judge_.look(live, dme, motion.throttle(), motion.gear(), now_);
        pressed_ = judged.pressed;
        records.track(live, judged.counts, judged.oil_low);
        const Value counted = dme.item(dme::knock);
        alarms.track(live, judged, knock.track(counted), dme, now_);
        const Value events = counted.valid ? Value(knock.events()) : Value();
        events_.track(Moment(now_, live, motion, events), judged, alarms.active(now_));
        share(now_, live, motion);
        return judged;
    }

    uint64_t now() const { return now_; }

    Vitals vitals;
    Motion motion;
    Dme dme;
    Knock knock;
    Records records;
    Alarms alarms;

private:
    Judge judge_;
    Events events_;
    uint64_t now_;
    bool pressed_;
};
}
#endif
