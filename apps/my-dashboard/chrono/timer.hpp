// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the intervals of one run: where each began, its value once it is over, and how far the run is from the best one
#ifndef APPS_MY_DASHBOARD_CHRONO_TIMER_HPP
#define APPS_MY_DASHBOARD_CHRONO_TIMER_HPP
#include "apps/my-dashboard/chrono/verdict.hpp"
#include "apps/my-dashboard/chrono/starter.hpp"
#include "apps/my-dashboard/chrono/trace.hpp"

namespace chrono {
class Timer {
public:
    Timer() : trace_(0), pull_(true), began_(0), begin_(0), finished_(0), news_(0), target_(-1) { clear(); }

    // begin: when the run began, at a standstill for a pull from rest
    void start(const Trace& trace, bool pull, unsigned begin) {
        trace_ = &trace;
        pull_ = pull;
        begin_ = begin;
        began_ = trace.speed_at(begin);
        finished_ = 0;
        target_ = -1;
        clear();
    }

    void step(const Spot& now, unsigned ms, Book& book, Run& run) {
        news_ = 0;
        for (int i = first(); i < end(); ++i) time(i, now, book, run);
        compare(now, ms, book);
    }

    const Gap& gap() const { return gap_; }
    int target() const { return target_; }  // the interval being timed, -1 for none
    unsigned news() const { return news_; }  // a bit for each interval finished in this step
    const Mark& mark(int i) const { return marks_[i]; }

private:
    enum { stay_ms = 1500 };  // how long a result stays in place of the gap

    int first() const { return pull_ ? 0 : pulls; }
    int end() const { return pull_ ? pulls : spans; }
    bool from_rest() const { return began_ < 1; }

    void clear() {
        gap_ = Gap();
        memset(done_, 0, sizeof done_);
        for (int i = 0; i < spans; ++i) marks_[i] = Mark();
    }

    void time(int i, const Spot& now, Book& book, Run& run) {
        const Span& s = span(i);
        Mark &start = marks_[i], over;
        if (done_[i]) return;
        if (!start.found && pull_ && !s.from) {
            if (from_rest()) start = trace_->beyond(begin_, rollout);
        } else if (!start.found) {
            start = trace_->passed(begin_, from_kmh(i), pull_);
        }
        if (!start.found) return;
        if (pull_) {
            over = trace_->passed(start.ms, to_kmh(i), true);
        } else if (now.kmh == 0) {
            over.found = true;
            over.ms = now.ms;
            over.metres = now.metres;
        }
        if (over.found) finish(i, over, book, run);
    }

    void finish(int i, const Mark& over, Book& book, Run& run) {
        const double seconds = (over.ms - marks_[i].ms) / 1000, metres = over.metres - marks_[i].metres;
        const int value = int(pull_ ? seconds * 100 + 0.5 : metres * 10 + 0.5);
        done_[i] = true;
        if (value < 1 || value > 32000) return;
        const int slope = trace_->slope(marks_[i].ms, over.ms);
        const Verdict verdict = judge(i, began_, slope);
        short curve[steps + 1];
        sample(i, curve);
        const Outcome result = book.enter(i, value, slope, verdict, curve);
        news_ |= 1u << i;
        finished_ = unsigned(over.ms);
        gap_.known = result.before != 0;
        gap_.value = value - result.before;
        if (worth(i, verdict) < worth(run.head, run.verdict)) {
            run.second = short(i);
            run.second_value = short(value);
            return;
        }
        run.second = run.head;
        run.second_value = run.value;
        run.head = short(i);
        run.value = short(value);
        run.verdict = verdict;
        run.slope = short(slope);
        run.best = short(result.before);
        run.fresh = result.fresh;
        run.time = short(seconds * 100 + 0.5);
        const double fast = from_kmh(i) / 3.6;
        if (!pull_) run.peak = short(fast * fast / (2 * 9.807 * metres) * 100 + 0.5);
    }

    // time or way from the interval's start to each step of its speed, -1 where it is not known
    void sample(int i, short* curve) const {
        const Span& s = span(i);
        for (int k = 0; k <= steps; ++k) {
            const float kmh = from_kmh(i) + (to_kmh(i) - from_kmh(i)) * k / steps;
            // after the rollout the car has some speed already
            const bool gone = !s.from && kmh <= trace_->speed_at(unsigned(marks_[i].ms));
            const Mark at = gone ? Mark() : trace_->passed(marks_[i].ms, kmh, pull_);
            curve[k] = at.found ? short(amount(i, at.ms, at.metres)) : short(gone || !k ? 0 : -1);
        }
    }

    int amount(int i, double ms, double metres) const {
        const double much = pull_ ? (ms - marks_[i].ms) / 10 : (metres - marks_[i].metres) * 10;
        return much < 0 ? 0 : much > 32000 ? 32000 : int(much + 0.5);
    }

    bool ahead(int i) const {
        const Span& s = span(i);
        if (done_[i]) return false;
        if (!pull_) return began_ >= from_kmh(i) + stop_lead;
        return s.from ? began_ <= from_kmh(i) : from_rest();
    }

    void compare(const Spot& now, unsigned ms, const Book& book) {
        target_ = -1;
        for (int i = first(); i < end(); ++i)
            if (ahead(i) && (target_ < 0 || nearer(i, target_))) target_ = i;
        if (target_ < 0 || !marks_[target_].found || (finished_ && ms - finished_ < stay_ms)) return;
        const Line& l = book.line(target_);
        const float from = from_kmh(target_), part = (now.kmh - from) / (to_kmh(target_) - from) * steps;
        const int k = int(part);
        if (!l.best[0] || part < 0 || k >= steps || l.curve[k] < 0 || l.curve[k + 1] < 0) return;
        const float best = l.curve[k] + (l.curve[k + 1] - l.curve[k]) * (part - k);
        gap_.known = true;
        gap_.value = amount(target_, now.ms, now.metres) - int(best + 0.5f);
    }

    const Trace* trace_;
    bool pull_, done_[spans];
    float began_;  // km/h
    unsigned begin_, finished_, news_;
    int target_;
    Gap gap_;
    Mark marks_[spans];
};
}
#endif
