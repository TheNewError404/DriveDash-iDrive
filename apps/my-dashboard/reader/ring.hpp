// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// each cylinder's ignition retard from angles that come two at a time, from neighbours in the firing order
#ifndef APPS_MY_DASHBOARD_READER_RING_HPP
#define APPS_MY_DASHBOARD_READER_RING_HPP
#include "apps/my-dashboard/dme_record.hpp"
#include <stdlib.h>

namespace dme {
// the two angles of a reply were put out within a few milliseconds, so their difference is not the engine's speed or
// load that changed between two reads; one such difference for each cylinder goes round the engine once
class Ring {
public:
    Ring() : count_(cylinders), difference_(), read_ms_() {}

    void fit(int count) { count_ = count; }
    int count() const { return count_; }

    // the cylinder, from 0, at a place of the firing order: 1-3-4-2, or 1-5-3-6-2-4
    int cylinder(int place) const {
        static const int four[4] = {0, 2, 3, 1}, six[cylinders] = {0, 4, 2, 5, 1, 3};
        return count_ == 4 ? four[place % 4] : six[place % cylinders];
    }

    // the angles at a place and at the one after it, in tenths of a degree
    void add(unsigned place, int angle, int next_angle, long long now) {
        difference_[place] = angle - next_angle;
        read_ms_[place] = now;
    }

    // when the oldest pair was read; 0 while one is missing or too old
    long long oldest(long long now) const {
        long long oldest = now;
        for (int i = 0; i < count_; ++i) {
            if (!read_ms_[i] || now - read_ms_[i] > lap_ms) return 0;
            if (read_ms_[i] < oldest) oldest = read_ms_[i];
        }
        return oldest;
    }

    // how far each cylinder stays behind the most advanced one, in tenths of a degree; false when the differences do
    // not add up to nearly nothing, as when a torque cut fell between two of them
    bool retards(int (&out)[cylinders]) const {
        int sum = 0;
        for (int i = 0; i < count_; ++i) sum += difference_[i];
        if (abs(sum) > closing_limit) return false;
        // in parts of a tenth, one for each cylinder, with the error shared out among them
        int angle[cylinders] = {0}, most = 0;
        for (int i = 0; i + 1 < count_; ++i) {
            const int next = angle[cylinder(i)] - (count_ * difference_[i] - sum);
            angle[cylinder(i + 1)] = next;
            if (next > most) most = next;
        }
        for (int i = 0; i < count_; ++i) out[i] = (most - angle[i] + count_ / 2) / count_;
        return true;
    }

private:
    enum { lap_ms = 9000, closing_limit = 45 };
    int count_;
    int difference_[cylinders];
    long long read_ms_[cylinders];
};
}
#endif