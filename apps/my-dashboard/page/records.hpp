// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the values the panel shows and their highest of this head unit run
#ifndef APPS_MY_DASHBOARD_PAGE_RECORDS_HPP
#define APPS_MY_DASHBOARD_PAGE_RECORDS_HPP
#include "apps/my-dashboard/page/numbers.hpp"
#include <stdint.h>

namespace dash {
// power in hp, boost and oil pressure gauge in mbar, rail pressure in bar, wastegate in percent open, ron as the DME
// learned it; in tenths: air to fuel ratio, volts, advance, the cylinders' retard and the percent of slope uphill
struct Readings {
    enum { cylinders = 6 };
    Value rpm, speed, torque, power, boost, boost_target, oil, oil_pressure, coolant, iat, gearbox, exhaust, rail;
    Value rail_target, wastegate, afr, afr_target, advance, retard[cylinders], ron, volts, slope;
    Value behind;    // the retard that the last two angles show between them
    int behind_who;  // its cylinder, from 0
    Readings() : behind_who(0) {}
};

// which samples may set a record: oil pressure read with the engine running; the others, by the time they were read,
// at full load, 0 for one that does not count
struct Counts {
    bool oil;
    uint64_t afr;
    Value retard;  // of one cylinder
    int who;
    Counts() : oil(false), afr(0), who(0) {}
};

// the smaller of two samples in a row, since a torque cut can spoil a single one
class Pair {
public:
    Pair() : last_(), stamp_(0) {}

    Value take(const Value& now, uint64_t stamp) {
        if (stamp && stamp == stamp_) return Value();
        const bool second = stamp && stamp_ && last_.valid && now.valid;
        const Value held = second ? Value(now.value < last_.value ? now.value : last_.value) : Value();
        last_ = now;
        stamp_ = stamp;
        return held;
    }

private:
    Value last_;
    uint64_t stamp_;
};

// one pair of angles counts once the next has a similar advance, since a gear change cuts the torque with the ignition
class Behind {
public:
    Behind() : stamp_(0), advance_(0), who_(0), good_who_(0) {}

    // stamp: 0 for a pair that was not read at full load
    void take(const Readings& now, uint64_t stamp, Counts& out) {
        if (!stamp) good_ = held_ = Value();
        if (stamp != stamp_) {
            enum { cut = 30 };
            const int change = now.advance.value - advance_;
            if (stamp && held_.valid && change <= cut && change >= -cut) {
                good_ = held_;
                good_who_ = who_;
            }
            held_ = stamp ? now.behind : Value();
            who_ = now.behind_who;
            advance_ = now.advance.value;
            stamp_ = stamp;
        }
        out.retard = good_;
        out.who = good_who_;
    }

private:
    uint64_t stamp_;
    int advance_, who_, good_who_;
    Value held_, good_;
};

inline void higher(Value& best, const Value& now) {
    if (now.valid && (!best.valid || now.value > best.value)) best = now;
}

inline void lower(Value& best, const Value& now) {
    if (now.valid && (!best.valid || now.value < best.value)) best = now;
}

// the cylinder with the most retard
inline Value worst(const Readings& r) {
    Value most;
    for (int i = 0; i < Readings::cylinders; ++i) higher(most, r.retard[i]);
    return most;
}

class Records {
public:
    Records() : oil_low_(false) {}

    const Readings& best() const { return best_; }
    // whether it was ever too low for its engine speed: at idle a low one is normal
    bool oil_low() const { return oil_low_; }

    // oil pressure and fuel quality keep their lowest value instead
    void track(const Readings& now, const Counts& counts, bool oil_low) {
        oil_low_ |= oil_low;
        higher(best_.rpm, now.rpm);
        higher(best_.speed, now.speed);
        higher(best_.torque, now.torque);
        higher(best_.power, now.power);
        higher(best_.boost, now.boost);
        higher(best_.oil, now.oil);
        higher(best_.coolant, now.coolant);
        higher(best_.iat, now.iat);
        higher(best_.gearbox, now.gearbox);
        higher(best_.exhaust, now.exhaust);
        higher(best_.rail, now.rail);
        lower(best_.ron, now.ron);
        if (counts.oil) lower(best_.oil_pressure, now.oil_pressure);
        higher(best_.afr, afr_.take(now.afr, counts.afr));
        higher(best_.retard[counts.who], counts.retard);
    }

private:
    Readings best_;
    Pair afr_;
    bool oil_low_;
};
}
#endif
