// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what the newest samples say about the engine; the state it was in when they were read decides if they count
#ifndef APPS_MY_DASHBOARD_PAGE_JUDGE_HPP
#define APPS_MY_DASHBOARD_PAGE_JUDGE_HPP
#include "apps/my-dashboard/page/dme.hpp"
#include "apps/my-dashboard/page/records.hpp"

namespace dash {
// since when a condition holds: a sample read before it began says nothing about it
class Since {
public:
    Since() : since_(0) {}
    void clear() { since_ = 0; }

    // whether a sample read at stamp is younger than the condition by so many milliseconds
    bool covers(bool holds, uint64_t now, uint64_t stamp, unsigned ms = 1000) {
        since_ = !holds ? 0 : since_ ? since_ : now;
        return since_ && stamp >= since_ + ms;
    }

private:
    uint64_t since_;
};

// the accelerator down at speed and in one gear: a gear change cuts the torque, and with it ignition and mixture
class Load {
public:
    Load() : gear_(gear_none) {}

    static bool pressed(const Value& pedal, const Value& rpm) {
        return pedal.valid && pedal.value >= load_pedal_pct && rpm.valid && rpm.value > load_rpm;
    }

    bool holds(const Value& pedal, const Value& rpm, unsigned gear) {
        const bool same = gear == gear_;
        gear_ = gear;
        return same && pressed(pedal, rpm);
    }

private:
    unsigned gear_;
};

// oil pressure too low, rail pressure too low for any running engine; at full load a mixture leaner and a rail
// pressure lower than the DME asks for, and a turbo that gives all it has without reaching the boost target
struct Judged {
    bool oil_low, rail_low, lean, starved, flat_out;
    bool pressed;  // full load, through a gear change as well
    Counts counts;
    Judged() : oil_low(false), rail_low(false), lean(false), starved(false), flat_out(false), pressed(false),
               counts() {}
};

class Judge {
public:
    void clear() {
        fast_.clear();
        running_.clear();
        loaded_.clear();
        flat_.clear();
    }

    // once per tick
    Judged look(const Readings& r, const Dme& dme, const Value& pedal, unsigned gear, uint64_t now) {
        const int rpm = r.rpm.valid ? r.rpm.value : 0;
        const bool load = load_.holds(pedal, r.rpm, gear);
        const uint64_t angles = dme.stamp(dme::behind), mixture = dme.stamp(dme::lambda);
        const uint64_t rail = dme.stamp(dme::rail), oil = dme.stamp(dme::oil_pressure);
        Judged j;
        j.pressed = Load::pressed(pedal, r.rpm);
        // from idle on, once the pressure is up; half a second later the engine still runs, so it was not going out
        j.counts.oil = running_.covers(rpm > running_rpm, now, oil, 5000) && now >= oil + 500;
        behind_.take(r, loaded_.covers(load, now, angles) ? angles : 0, j.counts);
        j.counts.afr = loaded_.covers(load, now, mixture) ? mixture : 0;
        j.oil_low = fast_.covers(rpm > oil_pressure_rpm, now, oil) && r.oil_pressure.valid &&
                    r.oil_pressure.value < oil_pressure_low_mbar;
        j.rail_low = running_.covers(rpm > running_rpm, now, rail) && r.rail.valid && r.rail.value < rail_low_bar;
        j.lean = j.counts.afr && loaded_.covers(load, now, dme.stamp(dme::lambda_target)) &&
                 r.afr.valid && r.afr_target.valid && r.afr.value - r.afr_target.value >= lean_margin;
        j.starved = loaded_.covers(load, now, rail) && loaded_.covers(load, now, dme.stamp(dme::rail_target)) &&
                    r.rail.valid && r.rail_target.valid &&
                    r.rail.value * 100 < r.rail_target.value * (100 - rail_margin_pct);
        // the oldest of the three values it compares
        const uint64_t targets = older(dme.stamp(dme::boost_target), dme.stamp(dme::wastegate));
        const uint64_t turbo = older(dme.stamp(dme::boost), targets);
        j.flat_out = flat_.covers(load && rpm > flat_out_rpm, now, turbo, 3000) && short_of_boost(r);
        return j;
    }

private:
    static uint64_t older(uint64_t a, uint64_t b) { return a < b ? a : b; }

    static bool short_of_boost(const Readings& r) {
        return r.boost.valid && r.boost_target.valid && r.wastegate.valid && r.wastegate.value <= wastegate_shut_pct &&
               r.boost_target.value - r.boost.value >= boost_margin_mbar;
    }

    Since fast_, running_, loaded_, flat_;  // each for one condition only
    Load load_;
    Behind behind_;
};
}
#endif
