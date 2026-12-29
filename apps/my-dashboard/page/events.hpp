// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the event register: when something turns red, the ten seconds before it and the five after it go to nbt_dash
#ifndef APPS_MY_DASHBOARD_PAGE_EVENTS_HPP
#define APPS_MY_DASHBOARD_PAGE_EVENTS_HPP
#include "apps/my-dashboard/page/event_text.hpp"
#include "apps/my-dashboard/page/judge.hpp"
#include "apps/my-dashboard/ram_files.h"
#include "platform/exchange/exchange.hpp"

namespace dash {
class Events {
public:
    Events() : next_(0), sent_(0), first_(0), zero_(0), until_(0), wall_(0), titled_(false) {
        memset(states_, 0, sizeof states_);
    }

    // once per tick, with what the car does now; alarms has a bit for each one that is shown
    void track(Moment now, const Judged& judged, unsigned alarms) {
        // an entry that is over but not handed over yet keeps its rows, and new causes wait for it
        if (zero_ && now.ms > until_) hand_over(now.ms);
        if (zero_ && now.ms > until_) return;
        now.began = begun(held(now.values, judged, alarms), now.ms);
        if (now.began) start(now);
        if (now.began || !next_ || now.ms >= moments_[(next_ - 1) % rows].ms + row_ms) push(now);
        if (zero_) hand_over(now.ms);
    }

private:
    enum { rows = 24, row_ms = 500, before_ms = 10000, after_ms = 5000 };
    struct State {
        uint64_t since, seen;  // how long a cause holds, and when it last did
    };

    static bool above(const Value& v, int limit) { return v.valid && v.value >= limit; }

    static unsigned held(const Readings& r, const Judged& j, unsigned alarms) {
        return alarms | j.flat_out << cause_turbo | j.rail_low << cause_fuel_pump |
               above(j.counts.retard, 10 * retard_hot) << cause_retard |
               above(r.oil, oil_hot) << cause_oil | above(r.coolant, coolant_hot) << cause_coolant |
               above(r.gearbox, gearbox_hot) << cause_gearbox | above(r.iat, iat_hot) << cause_intake |
               above(r.exhaust, exhaust_hot) << cause_downpipe;
    }

    // alarms have proved themselves already, the others must hold for a second; one that comes back is new only
    // after a while, so a number at the edge of its limit does not fill the register
    unsigned begun(unsigned mask, uint64_t now) {
        unsigned began = 0;
        for (int i = 0; i < causes; ++i) {
            State& s = states_[i];
            const bool holds = mask & (1u << i);
            s.since = !holds ? 0 : s.since ? s.since : now;
            if (!holds || now < s.since + (i < alarm_kinds ? 0 : 1000)) continue;
            if (!s.seen || now >= s.seen + (i < cold_engine ? 10000 : 60000)) began |= 1u << i;
            s.seen = now;
        }
        return began;
    }

    // a cause that begins during an entry makes it longer
    void start(const Moment& now) {
        until_ = now.ms + after_ms;
        if (zero_) return;
        zero_ = now.ms;
        first_ = now.began;
        wall_ = time(0);
        titled_ = false;
        sent_ = next_ > rows ? next_ - rows : 0;
        while (sent_ < next_ && moments_[sent_ % rows].ms + before_ms < now.ms) ++sent_;
    }

    void push(const Moment& now) {
        moments_[next_++ % rows] = now;
        if (next_ - sent_ > rows) sent_ = next_ - rows;
    }

    // at once when it begins, and the rest when it is over: leaving the page loses the rest only
    void hand_over(uint64_t now) {
        const bool over = now >= until_;
        if ((titled_ && !over && next_ - sent_ < rows / 2) || !access(RAM_DME_EVENT, F_OK)) return;
        text_.clear();
        if (!titled_) text_.title(wall_, first_);
        titled_ = true;
        for (; sent_ < next_; ++sent_) text_.row(moments_[sent_ % rows], zero_);
        publish(RAM_DME_EVENT, RAM_DME_EVENT ".tmp", text_.data(), text_.size());
        if (over) zero_ = 0;
    }

    Moment moments_[rows];
    State states_[causes];
    EventText text_;
    unsigned next_, sent_;   // rows made and rows handed over
    unsigned first_;         // the causes in the title
    uint64_t zero_, until_;  // when the entry began, 0 without one, and when it is over
    time_t wall_;
    bool titled_;
};
}
#endif
