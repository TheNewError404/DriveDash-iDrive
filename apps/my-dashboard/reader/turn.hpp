// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one request on its way: asked for, handed to the network, answered; and until when each of these may take
#ifndef APPS_MY_DASHBOARD_READER_TURN_HPP
#define APPS_MY_DASHBOARD_READER_TURN_HPP

namespace dme {
enum { reply_ms = 2000, pending_ms = 5000 };

class Turn {
public:
    Turn() : step_(none), handing_(false), answered_(false), since_(0), until_(0) {}

    bool idle() const { return step_ == none; }
    bool asked() const { return step_ == waiting; }
    bool out() const { return step_ == gone; }
    bool answered() const { return answered_; }
    bool handing() const { return handing_; }  // the call that sends it has not returned
    bool complete() const { return out() && answered_ && !handing_; }
    bool overdue(long long now) const { return !idle() && now >= until_ && (handing_ || !answered_); }
    long long since() const { return since_; }

    void ask(long long now) {
        step_ = waiting;
        answered_ = false;
        until_ = now + reply_ms;
    }
    void leave(long long now) {
        step_ = gone;
        handing_ = true;
        since_ = now;
        until_ = now + reply_ms;
    }
    void handed() { handing_ = false; }
    // the DME needs longer for this one, and says so
    void extend() { until_ = since_ + pending_ms; }
    void answer() { answered_ = true; }
    void end() { step_ = none; }

private:
    enum Step { none, waiting, gone };
    Step step_;
    bool handing_, answered_;
    long long since_, until_;
};
}
#endif
