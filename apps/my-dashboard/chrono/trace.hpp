// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the road speeds of the last minute with their distance and slope, and where a speed was passed in between
#ifndef APPS_MY_DASHBOARD_CHRONO_TRACE_HPP
#define APPS_MY_DASHBOARD_CHRONO_TRACE_HPP
#include "apps/my-dashboard/chrono/book.hpp"
#include "apps/my-dashboard/chrono/spans.hpp"

namespace chrono {
struct Spot {
    unsigned ms;
    float kmh;
    int slope;
    double metres;
};

// a moment between two spots; found is false when the speed was not passed
struct Mark {
    bool found;
    double ms, metres;
    Mark() : found(false), ms(0), metres(0) {}
};

class Trace {
public:
    enum { room = 1024, hole_ms = 3000 };  // after a hole nothing earlier counts
    Trace() : first_(0), count_(0) {}

    int count() const { return count_; }
    const Spot& at(int i) const { return spots_[(first_ + i) % room]; }
    const Spot& last() const { return at(count_ - 1); }

    void add(unsigned ms, float kmh, int slope) {
        if (count_ && (ms <= last().ms || ms - last().ms > hole_ms)) {
            if (ms == last().ms) return;
            count_ = 0;
        }
        push(ms, kmh, slope);
    }

    float speed_at(unsigned ms) const {
        for (int i = count_ - 1; i > 0; --i) {
            const Spot &a = at(i - 1), &b = at(i);
            if (a.ms > ms) continue;
            if (b.ms <= ms) return b.kmh;
            return a.kmh + (b.kmh - a.kmh) * float(ms - a.ms) / float(b.ms - a.ms);
        }
        return count_ ? at(0).kmh : 0;
    }

    double metres_at(double ms) const {
        for (int i = count_ - 1; i > 0; --i) {
            const Spot &a = at(i - 1), &b = at(i);
            if (a.ms > ms) continue;
            const double part = (ms - a.ms) / (b.ms - a.ms);
            return a.metres + (b.metres - a.metres) * (part > 1 ? 1 : part);
        }
        return count_ ? at(0).metres : 0;
    }

    // the last moment at a standstill before the car moved off, from since on
    Mark departure(unsigned since) const {
        Mark m;
        for (int i = 1; i < count_; ++i)
            if (at(i).ms >= since && at(i - 1).kmh == 0 && at(i).kmh > 0) set(m, at(i - 1), at(i), 0);
        return m;
    }

    // where the car had gone so many metres since a moment
    Mark beyond(unsigned since, double metres) const {
        Mark m;
        const double goal = metres_at(since) + metres;
        for (int i = 1; i < count_ && !m.found; ++i)
            if (at(i).ms > since && at(i).metres >= goal)
                set(m, at(i - 1), at(i), (goal - at(i - 1).metres) / (at(i).metres - at(i - 1).metres));
        return m;
    }

    // where kmh was first reached after since, upwards or downwards
    Mark passed(double since, float kmh, bool up) const {
        Mark m;
        for (int i = 1; i < count_ && !m.found; ++i) {
            const Spot &a = at(i - 1), &b = at(i);
            if (b.ms < since || (up ? a.kmh >= kmh || b.kmh < kmh : a.kmh < kmh || b.kmh >= kmh)) continue;
            set(m, a, b, (kmh - a.kmh) / (b.kmh - a.kmh));
            if (m.ms < since) m.found = false;
        }
        return m;
    }

    // mean of the slope over the way between two moments, none when part of it is unknown
    int slope(double from, double to) const {
        double climb = 0, road = 0;
        for (int i = 1; i < count_; ++i) {
            const Spot &a = at(i - 1), &b = at(i);
            if (b.ms <= from || a.ms >= to) continue;
            if (b.slope == none) return none;
            climb += double(b.slope) * (b.metres - a.metres);
            road += b.metres - a.metres;
        }
        if (road <= 0) return none;
        const double mean = climb / road;
        return int(mean < 0 ? mean - 0.5 : mean + 0.5);
    }

private:
    void push(unsigned ms, float kmh, int slope) {
        Spot next = {ms, kmh, slope, 0};
        if (count_) next.metres = last().metres + (last().kmh + kmh) / 7200.0 * (ms - last().ms);
        if (count_ == room) first_ = (first_ + 1) % room;
        else ++count_;
        spots_[(first_ + count_ - 1) % room] = next;
    }

    static void set(Mark& m, const Spot& a, const Spot& b, float part) {
        m.found = true;
        m.ms = a.ms + double(b.ms - a.ms) * part;
        m.metres = a.metres + (b.metres - a.metres) * part;
    }

    Spot spots_[room];
    int first_, count_;
};

// the run's speeds in tenths of km/h, evenly over its time or over its way
inline void resample(const Trace& trace, unsigned begin, bool way, short* out) {
    const Spot& end = trace.last();
    const double first = way ? trace.metres_at(begin) : begin, whole = (way ? end.metres : end.ms) - first;
    int i = 1;
    for (int k = 0; k <= points; ++k) {
        const double at = first + whole * k / points;
        while (i < trace.count() - 1 && (way ? trace.at(i).metres : trace.at(i).ms) < at) ++i;
        const Spot &a = trace.at(i - 1), &b = trace.at(i);
        const double low = way ? a.metres : a.ms, high = way ? b.metres : b.ms;
        const double part = high > low ? (at - low) / (high - low) : 1;
        out[k] = short((a.kmh + (b.kmh - a.kmh) * (part < 0 ? 0 : part > 1 ? 1 : part)) * 10 + 0.5);
    }
}
}
#endif
