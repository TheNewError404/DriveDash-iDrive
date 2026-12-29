// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// follows the car, opens a run when a pull or a braking begins and keeps what the page shows of it
#ifndef APPS_MY_DASHBOARD_CHRONO_WATCH_HPP
#define APPS_MY_DASHBOARD_CHRONO_WATCH_HPP
#include "apps/my-dashboard/chrono/feel.hpp"
#include "apps/my-dashboard/chrono/timer.hpp"

namespace chrono {
class Watch {
public:
    Watch() : slope_(none), news_(0), begin_(0), brief_until_(0), standing_(false), moving_(false), changed_(false) {
        memset(&run_, 0, sizeof run_);
    }

    Book book;

    void speed(unsigned ms, int kmh) { feel_.fill(trace_, ms, kmh, slope_); }

    // the sensor is silent at a standstill, where the speeds tell the same
    Moment complete(Moment m) const {
        if (m.along == none) m.along = pace(m.ms);
        return m;
    }

    void tick(const Moment& m) {
        slope_ = m.slope;
        news_ = 0;
        feel_.add(m);
        const Mode before = starter_.mode();
        Moment felt = m;
        felt.along = pace(m.ms);
        starter_.step(felt);
        const Mode now = starter_.mode();
        if (before != idle && now != before) close(m);
        if (now != idle && now != before) open();
        if (now != idle) follow(m);
    }

    // idle until the car moves
    Mode live() const { return moving_ ? starter_.mode() : idle; }
    const Run& run() const { return run_; }
    // the run going on, for a moment one that timed nothing, else the last good one
    const Run& shown(Mode mode, unsigned now) const {
        return run_.kind == mode && (live() == mode || now < brief_until_) ? run_ : book.run(mode);
    }
    const Timer& timer() const { return timer_; }
    const Trace& trace() const { return trace_; }
    unsigned news() const { return news_; }  // a bit for each interval finished in this tick

    // whether the book has something new to save
    bool changed() const { return changed_; }
    void saved() { changed_ = false; }

private:
    // early_ms: an automatic may creep off before the pedal is down
    enum { brief_ms = 6000, early_ms = 1000, creep_kmh = 10 };

    // thousandths of g from the car's last speeds, which the times are made of too; the newest holds until the next
    int pace(unsigned ms) const {
        enum { over_ms = 500, late_ms = 700 };
        if (trace_.count() < 2 || ms < over_ms) return none;
        if (ms - trace_.last().ms < late_ms) ms = trace_.last().ms;
        const float change = trace_.speed_at(ms) - trace_.speed_at(ms - over_ms);
        return int(change / 3.6f / 9.807f * 1000 * 1000 / over_ms);
    }

    void open() {
        memset(&run_, 0, sizeof run_);
        run_.kind = short(starter_.mode());
        run_.head = run_.second = -1;
        run_.slope = none;
        brief_until_ = 0;
        begin_ = starter_.began();
        if (trace_.count() && begin_ < trace_.at(0).ms) begin_ = trace_.at(0).ms;
        if (run_.kind == pulling && trace_.speed_at(begin_) <= creep_kmh) {
            const Mark start = trace_.departure(begin_ - early_ms);
            if (start.found && start.ms < begin_) begin_ = unsigned(start.ms);
        }
        standing_ = trace_.speed_at(begin_) < 1;
        moving_ = !standing_;
        if (moving_) timer_.start(trace_, run_.kind == pulling, begin_);
    }

    // a pull from rest begins when the car moves off
    bool off() {
        const Mark start = trace_.departure(begin_ - early_ms);
        if (!start.found) return false;
        begin_ = unsigned(start.ms);
        standing_ = false;
        moving_ = true;
        timer_.start(trace_, run_.kind == pulling, begin_);
        return true;
    }

    void follow(const Moment& m) {
        if (trace_.count() < 2 || (standing_ && !off())) return;
        if (run_.kind == pulling && m.hp > run_.peak) run_.peak = short(m.hp);
        timer_.step(trace_.last(), m.ms, book, run_);
        news_ = timer_.news();
        changed_ |= news_ != 0;
        measure(trace_.last());
    }

    void close(const Moment& m) {
        follow(m);
        const bool moved = moving_;
        moving_ = false;
        if (run_.head >= 0) {
            book.keep(run_);
            changed_ = true;
        } else if (moved) {
            brief_until_ = m.ms + brief_ms;
        }
    }

    void measure(const Spot& now) {
        const bool pull = run_.kind == pulling;
        const double long_ms = now.ms - double(begin_), start = trace_.metres_at(begin_), way = now.metres - start;
        const double much = pull ? long_ms / 10 : way * 10;
        run_.from = short(trace_.speed_at(begin_));
        run_.to = short(now.kmh);
        run_.length = short(much < 1 ? 1 : much > 32000 ? 32000 : much + 0.5);
        if (run_.head < 0 && long_ms < 320000) run_.time = short(long_ms / 10);
        resample(trace_, begin_, !pull, run_.curve);
        if (run_.head < 0) return;
        const Mark& a = timer_.mark(run_.head);
        const double first = pull ? (a.ms - begin_) / 10 : (a.metres - start) * 10;
        run_.begin = part(first);
        run_.end = part(first + run_.value);
    }

    short part(double much) const {
        const double thousandths = much / run_.length * 1000 + 0.5;
        return short(thousandths < 0 ? 0 : thousandths > 1000 ? 1000 : thousandths);
    }

    Trace trace_;
    Feel feel_;
    Starter starter_;
    Timer timer_;
    Run run_;
    int slope_;
    unsigned news_, begin_, brief_until_;
    bool standing_, moving_, changed_;
};
}
#endif