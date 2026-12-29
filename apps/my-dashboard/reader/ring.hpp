// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// each cylinder's ignition retard from angles that come two at a time, from neighbours in the firing order
#ifndef APPS_MY_DASHBOARD_READER_RING_HPP
#define APPS_MY_DASHBOARD_READER_RING_HPP
#include "apps/my-dashboard/dme_record.hpp"
#include <stdlib.h>

namespace dme {
// the two angles of a reply were put out within a few milliseconds, so their difference is not the engine's speed or
// load that changed between two reads; six such differences go round the engine once
class Ring {
public:
    Ring() : difference_(), read_ms_() {}

    // the cylinder at one place of the firing order 1-5-3-6-2-4, counted from 0
    static unsigned cylinder(unsigned place) {
        static const unsigned firing[cylinders] = {0, 4, 2, 5, 1, 3};
        return firing[place % cylinders];
    }

    // the angles of a cylinder and of the one that fires after it, in tenths of a degree
    void add(unsigned first, int angle, int next_angle, long long now) {
        for (unsigned i = 0; i < cylinders; ++i) {
            if (cylinder(i) != first) continue;
            difference_[i] = angle - next_angle;
            read_ms_[i] = now;
        }
    }

    // when the oldest pair was read; 0 while one is missing or too old
    long long oldest(long long now) const {
        long long oldest = now;
        for (int i = 0; i < cylinders; ++i) {
            if (!read_ms_[i] || now - read_ms_[i] > lap_ms) return 0;
            if (read_ms_[i] < oldest) oldest = read_ms_[i];
        }
        return oldest;
    }

    // how far each cylinder stays behind the most advanced one, in tenths of a degree; false when the differences do
    // not add up to nearly nothing, as when a torque cut fell between two of them
    bool retards(int (&out)[cylinders]) const {
        int sum = 0;
        for (int i = 0; i < cylinders; ++i) sum += difference_[i];
        if (abs(sum) > closing_limit) return false;
        // in sixtieths of a degree, with the error shared out among the six
        int angle[cylinders] = {0}, most = 0;
        for (int i = 0; i + 1 < cylinders; ++i) {
            const int next = angle[cylinder(i)] - (cylinders * difference_[i] - sum);
            angle[cylinder(i + 1)] = next;
            if (next > most) most = next;
        }
        for (int i = 0; i < cylinders; ++i) out[i] = (most - angle[i] + cylinders / 2) / cylinders;
        return true;
    }

private:
    enum { lap_ms = 9000, closing_limit = 45 };
    int difference_[cylinders];
    long long read_ms_[cylinders];
};
}
#endif
