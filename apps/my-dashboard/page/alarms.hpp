// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the named alarms and the cold engine reminder: which one the panel shows, and for how long
#ifndef APPS_MY_DASHBOARD_PAGE_ALARMS_HPP
#define APPS_MY_DASHBOARD_PAGE_ALARMS_HPP
#include "apps/my-dashboard/page/judge.hpp"

namespace dash {
// driven harder than cold oil likes, by rules of thumb
inline bool strained(const Readings& r) {
    if (!r.oil.valid || r.oil.value >= oil_warm_engine) return false;
    const bool icy = r.oil.value < oil_icy;
    const int rpm = icy ? int(icy_rpm) : int(rpm_cold_line), nm = icy ? icy_nm : cold_nm;
    return (r.rpm.valid && r.rpm.value > rpm) || (r.torque.valid && r.torque.value > nm);
}

class Alarms {
public:
    Alarms() { clear(); }
    void clear() { memset(states_, 0, sizeof states_); }

    // once per tick; knock is true when the DME has counted a new superknock
    void track(const Readings& r, const Judged& j, bool knock, const Dme& dme, uint64_t now) {
        see(alarm_oil_pressure, j.oil_low, dme.stamp(dme::oil_pressure), 2, now);
        see(alarm_knock, knock, now, 1, now);
        see(alarm_lean, j.lean, dme.stamp(dme::lambda), 3, now);
        see(alarm_rail, j.starved, dme.stamp(dme::rail), 2, now);
        // the car's own values count once per tick, ten a second
        see(cold_engine, strained(r), now, 5, now);
    }

    // the most urgent one, alarm_kinds without any
    int current(uint64_t now) const {
        int kind = 0;
        while (kind < alarm_kinds && !shown(states_[kind], now)) ++kind;
        return kind;
    }

    // a bit for each one that is shown or would be without the others
    unsigned active(uint64_t now) const {
        unsigned mask = 0;
        for (int kind = 0; kind < alarm_kinds; ++kind) mask |= unsigned(shown(states_[kind], now)) << kind;
        return mask;
    }

    // an alarm, not the reminder
    bool urgent(uint64_t now) const { return current(now) < cold_engine; }
    // in its first seconds an alarm turns the panel red, later its name and its number are enough
    bool fresh(uint64_t now) const { return urgent(now) && now < states_[current(now)].since + alarm_red_ms; }

private:
    struct State {
        unsigned samples;             // how many in a row
        uint64_t stamp, since, seen;  // the newest one, when the alarm began and when it last held
    };

    static bool shown(const State& s, uint64_t now) { return s.seen && now < s.seen + alarm_hold_ms; }

    // an alarm needs several samples in a row, and stays for a while after the last one
    void see(int kind, bool holds, uint64_t stamp, unsigned needed, uint64_t now) {
        State& s = states_[kind];
        if (!holds) s.samples = 0;
        else if (stamp != s.stamp || !s.samples) ++s.samples;
        s.stamp = stamp;
        if (s.samples < needed) return;
        if (!shown(s, now)) s.since = now;
        s.seen = now;
    }

    State states_[alarm_kinds];
};
}
#endif
