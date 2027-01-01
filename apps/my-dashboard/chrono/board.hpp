// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what the page's centre and its table of the best runs show, from the timed runs and the car's state
#ifndef APPS_MY_DASHBOARD_CHRONO_BOARD_HPP
#define APPS_MY_DASHBOARD_CHRONO_BOARD_HPP
#include "apps/my-dashboard/chrono/side.hpp"

namespace chrono {
class Board {
public:
    Board() : along_(none), across_(none) {
        memset(most_, 0, sizeof most_);
        memset(trail_, 0, sizeof trail_);
    }

    // once per tick; the body feels a force against the acceleration
    void track(const Moment& m) {
        along_ = steady(along_, m.along);
        across_ = steady(across_, m.across);
        const int along = known(along_), across = known(across_);
        const int forces[] = {along, -along, -across, across};
        for (int i = 0; i < 4; ++i)
            if (forces[i] > most_[i]) most_[i] = forces[i];
        memmove(trail_, trail_ + 1, sizeof trail_ - sizeof trail_[0]);
        trail_[4][0] = along;
        trail_[4][1] = across;
    }

    void fill(View& v, const Watch& w, const Moment& m, bool best) const {
        const Mode mode = w.live();
        v.look = best ? look_best : mode == pulling ? look_pulling : mode == braking ? look_braking : look_idle;
        if (best) {
            for (int i = 0; i < spans; ++i) row(v.rows[i], w.book.line(i), i);
            return;
        }
        Side(w, m, pulling).fill(v.wings[0]);
        Side(w, m, braking).fill(v.wings[1]);
        centre(v.centre, w, m);
    }

private:
    static int known(int value) { return value == none ? 0 : value; }

    // the sensor's noise would draw a new picture at every tick
    static int steady(int shown, int measured) {
        enum { least = 12, round_to = 10 };
        if (measured == none) return none;
        const int felt = -measured, away = felt - shown;
        if (shown != none && away < least && away > -least) return shown;
        return (felt + (felt < 0 ? -round_to / 2 : round_to / 2)) / round_to * round_to;
    }

    void centre(Centre& c, const Watch& w, const Moment& m) const {
        c.mode = w.live();
        c.speed = number(speed_shown(m.kmh));
        c.slope = m.slope;
        if (c.mode != idle) return run(c, w, m);
        c.along = along_;
        c.across = across_;
        memcpy(c.most, most_, sizeof most_);
        memcpy(c.trail, trail_, sizeof trail_);
    }

    static void run(Centre& c, const Watch& w, const Moment& m) {
        enum { full_kmh = 250 };
        const Run& r = w.run();
        const Gap& gap = w.timer().gap();
        const bool pull = c.mode == pulling;
        const int lit = (ring_segments * known(m.kmh) + full_kmh / 2) / full_kmh;
        c.lit = lit > ring_segments ? int(ring_segments) : lit;
        c.gap_color = white;
        if (gap.known) {
            const Word much = pull ? Word().fixed(gap.value, 100, 1) : way(gap.value);
            const bool behind = gap.value > 0 && strcmp(much.text, "0.0") && strcmp(much.text, "0");
            c.lead = Word("vs best");
            c.gap = Word(behind ? "+" : "").add(much.text);
            c.gap_unit = Word(pull ? "s" : way_unit);
            c.gap_color = behind ? amber : green;
        } else {
            c.lead = Word("from");
            c.gap = number(speed_shown(r.from));
            c.gap_unit = Word(speed_unit);
        }
        c.value = pull ? Word().fixed(r.length, 100, 1) : way(r.length);
        c.unit = Word(pull ? "s" : way_unit);
        c.below = pull ? number(power_shown(m.hp)) : Word().fixed(r.time, 100, 1);
        c.below_unit = Word(pull ? "hp" : "s");
    }

    // eight squares for the best, one less for every two percent behind it
    static void row(Row& r, const Line& l, int i) {
        r.span = range(i);
        for (int k = 0; k < places && l.best[k]; ++k) {
            const int behind = ((l.best[k] - l.best[0]) * 50 + l.best[0] / 2) / l.best[0];
            r.values[k] = result(i, l.best[k]);
            r.lit[k] = behind > 7 ? 1 : 8 - behind;
        }
    }

    int along_, across_;  // thousandths of g to the front and to the right
    int most_[4];         // front, rear, left, right
    int trail_[5][2];
};
}
#endif
