// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// how the speed went between two speeds of the car, told by its accelerometer
#ifndef APPS_MY_DASHBOARD_CHRONO_FEEL_HPP
#define APPS_MY_DASHBOARD_CHRONO_FEEL_HPP
#include "apps/my-dashboard/chrono/trace.hpp"

namespace chrono {
class Feel {
public:
    Feel() : first_(0), count_(0), still_(0) {}

    void add(const Moment& m) {
        if (m.along == none) return;
        // a road that rises or falls is felt at a standstill too
        if (m.kmh == 0 && m.gas < 5) still_ += (m.along - still_) / 8;
        const Force next = {m.ms, float(m.along)};
        if (count_ == room) first_ = (first_ + 1) % room;
        else ++count_;
        forces_[(first_ + count_ - 1) % room] = next;
    }

    // the car reads its speed every half second, cuts it down to whole km/h and sends it only when that has changed
    void fill(Trace& trace, unsigned ms, int whole, int slope) const {
        const float kmh = whole > 0 ? whole + 0.5f : 0;
        if (trace.count() && ms > trace.last().ms && ms - trace.last().ms <= Trace::hole_ms) {
            const Spot before = trace.last();
            if (ms > before.ms + beat_ms) trace.add(ms - beat_ms, before.kmh, slope);
            if (kmh == before.kmh) return;
            between(trace, ms, kmh, slope);
        }
        trace.add(ms, kmh, slope);
    }

private:
    enum { room = 16, beat_ms = 500, astray = 200 };
    struct Force {
        unsigned ms;
        float along;  // thousandths of g
    };
    struct Piece {
        unsigned ms;    // its end
        float pushed;   // thousandths of g times milliseconds
    };

    // the forces felt since a moment; the last one holds until the speed came
    int pieces(unsigned from, unsigned to, Piece* out) const {
        int n = 0;
        unsigned at = from;
        float last = 0;
        for (int i = 0; i < count_; ++i) {
            const Force& f = forces_[(first_ + i) % room];
            if (f.ms <= from || f.ms >= to) continue;
            out[n].ms = f.ms;
            out[n++].pushed = f.along * (f.ms - at);
            at = f.ms;
            last = f.along;
        }
        if (!n) return 0;
        out[n].ms = to;
        out[n++].pushed = last * (to - at);
        return n;
    }

    // the forces give the shape and the two speeds the size
    void between(Trace& trace, unsigned ms, float kmh, int slope) const {
        Piece all[room + 1];
        const Spot from = trace.last();
        const int n = pieces(from.ms, ms, all);
        const float per_push = 9.807f * 3.6f / 1e6f, change = kmh - from.kmh;
        // to or from a standstill the car moves in a part of the time only, so what pushes the other way is left out
        const bool rest = from.kmh == 0 || kmh == 0;
        const float zero = from.kmh == 0 ? still_ : 0;
        float sum = 0;
        unsigned at = from.ms;
        for (int i = 0; i < n; ++i) {
            if (rest) all[i].pushed -= zero * (all[i].ms - at);
            if (rest && all[i].pushed * change < 0) all[i].pushed = 0;
            sum += all[i].pushed;
            at = all[i].ms;
        }
        const float extra = (sum - change / per_push) / (ms - from.ms);
        if (rest ? sum == 0 : extra < -astray || extra > astray) return;
        float now = from.kmh;
        at = from.ms;
        for (int i = 0; i < n - 1; ++i) {
            now += rest ? change * all[i].pushed / sum : (all[i].pushed - extra * (all[i].ms - at)) * per_push;
            at = all[i].ms;
            trace.add(at, now, slope);
        }
    }

    Force forces_[room];
    int first_, count_;
    float still_;
};
}
#endif
