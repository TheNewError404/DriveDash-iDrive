// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what a reply with values leaves in the record
#include "apps/my-dashboard/reader/session.hpp"

namespace dme {
void Session::set(Item item, int value, long long now) {
    record_.ms[item] = now;
    record_.value[item] = value;
}

// the record holds the sum once every counter has been read
void Session::count(unsigned part, unsigned raw, long long now) {
    counter_raw_[part] = raw;
    counters_seen_ |= 1u << part;
    if (counters_seen_ != (1u << knock_counters) - 1) return;
    unsigned sum = 0;
    for (unsigned i = 0; i < knock_counters; ++i) sum += counter_raw_[i];
    set(knock, int(sum), now);
    plan_.answered(knock);
}

// two cylinders' angles of the reply being stored: the higher one is shown at once, and once round the engine the
// retards follow with the time of the oldest pair behind them
void Session::pair(unsigned second, long long now) {
    const int angle = event_.value[second - 1], next_angle = event_.value[second];
    set(advance, angle > next_angle ? angle : next_angle, now);
    plan_.answered(advance);
    ring_.add(request_.part[second - 1], angle, next_angle, now);
    set(behind, angle < next_angle ? next_angle - angle : angle - next_angle, now);
    set(behind_who, ring_.cylinder(request_.part[angle < next_angle ? second - 1 : second]), now);
    const long long oldest = ring_.oldest(now);
    if (!oldest) return;
    int retard[cylinders];
    if (!ring_.retards(retard)) return;
    for (int i = 0; i < ring_.count(); ++i) set(Item(retard_1 + i), retard[i], oldest);
}

void Session::store(const Reply& reply, long long now) {
    heard_ = true;
    pauses_ = 0;
    ++stored_;
    if (request_.count > 1) {
        if (request_.count > proven_) proven_ = request_.count;
        // the group that failed once is the only one asked until it is judged
        struck_ = 0;
        waits_ = false;
    }
    for (unsigned i = 0; i < request_.count; ++i) {
        const Item item = request_.item[i];
        const int value = physical(item, reply.raw[i]);
        const bool fits = value >= spec(item).low && value <= spec(item).high;
        event_.raw[i] = reply.raw[i];
        event_.value[i] = value;
        event_.plausible[i] = fits;
        refusals_[item] = 0;
        // the counters count as answered once all have been read, the angles once a pair has come
        if (item != knock && item != advance) plan_.answered(item);
        // a value outside its limits is never shown, and asked again in its turn: it can come back
        if (!fits) continue;
        if (item == knock) count(request_.part[i], reply.raw[i], now);
        else if (item != advance) set(item, value, now);
        else if (i && request_.item[i - 1] == advance && event_.plausible[i - 1]) pair(i, now);
    }
}
}
