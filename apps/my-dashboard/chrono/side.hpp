// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one side of the page as texts and a curve: the pull or the braking that is going on, or the last one
#ifndef APPS_MY_DASHBOARD_CHRONO_SIDE_HPP
#define APPS_MY_DASHBOARD_CHRONO_SIDE_HPP
#include "apps/my-dashboard/chrono/gauge.hpp"
#include "apps/my-dashboard/chrono/watch.hpp"

namespace chrono {
inline Word number(int n) { return n == none ? Word("-") : Word().add(n); }
// whole metres or feet, and tenths of a second
inline Word way(int tenths) { return Word().fixed(way_shown(tenths), 10, 0); }
inline Word speed(int kmh) { return number(speed_shown(kmh)).add(" ").add(speed_unit); }
inline Word result(int i, int value) { return stops(i) ? way(value) : Word().fixed(value, 100, 1); }

class Side {
public:
    Side(const Watch& watch, const Moment& now, Mode mode)
        : watch_(watch), now_(now), run_(watch.shown(mode, now.ms)), pull_(mode == pulling),
          live_(watch.live() == mode), span_(run_.head >= 0 ? run_.head : live_ ? watch.timer().target() : -1) {}

    void fill(Wing& w) const {
        w.awake = live_ || watch_.live() == idle;
        w.slope = none;
        if (!run_.length) return empty(w);
        const Word g = now_.along == none ? Word("-") : Word().fixed(abs_(now_.along), 1000, 2);
        w.title = run_.head >= 0 ? range(run_.head).add(" ").add(speed_unit) : Word(pull_ ? "Pull" : "Braking");
        w.value = run_.head >= 0 ? result(run_.head, run_.value) : live_ ? g : result(any(), run_.length);
        w.unit = Word(run_.head < 0 && live_ ? "g" : unit());
        if (run_.head >= 0) timed(w);
        else going(w);
        w.first = speed(run_.from);
        if (!live_) w.last = speed(run_.to);
        last_three(w);
        curve(w);
    }

private:
    static int abs_(int n) { return n < 0 ? -n : n; }
    int any() const { return pull_ ? 0 : int(pulls); }
    const char* unit() const { return pull_ ? "s" : way_unit; }
    unsigned bright() const { return palette(!pull_).bright; }

    void empty(Wing& w) const {
        w.title = Word(pull_ ? "Pull" : "Braking");
        w.hints[0] = Word(pull_ ? "Full throttle" : "Brake hard");
        w.hints[1] = Word("from any speed");
    }

    static void note(Note& n, const Word& name, const Word& value, const char* unit, unsigned color = white) {
        n.name = name;
        n.value = value;
        n.unit = Word(unit);
        n.color = color;
    }
    void peak(Note& n) const { note(n, Word("Peak"), number(run_.peak ? power_shown(run_.peak) : int(none)), "hp"); }
    void best(Note& n) const {
        const int value = span_ < 0 ? 0 : watch_.book.line(span_).best[0];
        if (value) note(n, Word("Best"), result(span_, value), unit(), bright());
    }

    void going(Wing& w) const {
        if (pull_) peak(w.notes[0]);
        best(w.notes[pull_ ? 1 : 0]);
    }

    // a badge stands where the third note would be
    void timed(Wing& w) const {
        if (pull_) peak(w.notes[0]);
        else note(w.notes[0], Word("Time"), Word().fixed(run_.time, 100, 1), "s");
        if (!pull_) note(w.notes[1], Word("Brake"), Word().fixed(run_.peak, 100, 2), "g");
        else if (run_.second >= 0) note(w.notes[1], range(run_.second), result(run_.second, run_.second_value), "s");
        const bool room = pull_ && run_.second < 0;
        if (run_.verdict == fine && !run_.fresh) return best(w.notes[room ? 1 : 2]);
        w.badge_color = run_.verdict == fine ? 0x1d8f4a : unsigned(amber);
        w.badge = Word(run_.verdict == fine ? "New best" : run_.verdict == short_lead ? "Short run-up" :
                       run_.verdict == no_slope ? "No slope" : pull_ ? "Downhill" : "Uphill");
        if (room && run_.verdict != fine) best(w.notes[1]);
        w.slope = run_.slope;
        w.slope_bad = run_.verdict == steep;
    }

    // one that did not count is amber when it is the newest, else grey
    void last_three(Wing& w) const {
        if (run_.head >= 0) w.slope = run_.slope;
        if (span_ < 0) return;
        const Line& l = watch_.book.line(span_);
        w.three_unit = Word(unit());
        for (int i = 0; i < places && l.last[i]; ++i) {
            w.three[i] = result(span_, l.last[i]);
            const bool good = l.verdict[i] == fine;
            const unsigned first = good ? bright() : unsigned(amber), older = good ? white : grey;
            w.three_color[i] = i ? older : first;
        }
    }

    // how much of the chart a run fills that is still going on: a pull's time to at least five seconds, a braking's way
    // to where the car would stop
    int done() const {
        if (!live_) return 1000;
        float whole = run_.length * 1.25f;
        if (pull_ && whole < 500) whole = 500;
        if (!pull_) {
            const float v = now_.kmh == none ? 0 : now_.kmh / 3.6f;
            const float g = now_.along == none || now_.along > -300 ? 0.3f : now_.along / -1000.0f;
            whole = run_.length + 10 * v * v / (2 * 9.807f * g);
        }
        const int part = int(1000 * run_.length / whole + 0.5f);
        return part < 1 ? 1 : part > 1000 ? 1000 : part;
    }

    void curve(Wing& w) const {
        float low = 0, high = run_.from;
        if (pull_) {
            for (int i = 0; i <= points; ++i) high = run_.curve[i] > 10 * high ? run_.curve[i] / 10.0f : high;
            const float gain = high - run_.from;
            low = run_.from - gain / 5 > 0 ? run_.from - gain / 5 : 0;
            high += 3 + (live_ ? 0.15f * gain : 0);
        }
        const float range = high - low < 20 ? 20 : high - low;
        w.done = done();
        for (int i = 0; i <= points; ++i) w.curve[i] = short((run_.curve[i] / 10.0f - low) / range * 1000 + 0.5f);
        if (run_.head < 0) return;
        w.zone[0] = run_.begin * w.done / 1000;
        w.zone[1] = run_.end * w.done / 1000;
        const Span& s = span(run_.head);
        if (s.from) w.marks[0] = number(s.from);
        if (s.to) w.marks[1] = number(s.to);
    }

    const Watch& watch_;
    const Moment& now_;
    const Run& run_;
    const bool pull_, live_;
    const int span_;  // the interval that the best and the last three belong to, -1 for none
};
}
#endif
