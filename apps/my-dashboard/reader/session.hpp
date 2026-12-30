// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one outstanding read at a time; a failed exchange pauses the reading and does not end the reader
#ifndef APPS_MY_DASHBOARD_READER_SESSION_HPP
#define APPS_MY_DASHBOARD_READER_SESSION_HPP
#include "apps/my-dashboard/reader/engines.hpp"
#include "apps/my-dashboard/reader/plan.hpp"
#include "apps/my-dashboard/reader/turn.hpp"

namespace dme {
enum Status { ok = 0, usage = 2, link_error = 3, registry_error = 4, exchange_error = 5, local_error = 6, locked = 7 };
// quick_gap_ms, gap_ms: the pause between two reads, and the one after the DME has missed one
// quiet_ms: the pause after the DME gave no answer; asleep_ms: the pause after asleep_after of them in a row
enum { quick_gap_ms = 100, gap_ms = 150, quiet_ms = 5000, asleep_ms = 20000, asleep_after = 6,
       refusal_limit = 3, nameless_limit = 3 };

// the last reply, for the reader log; limit: set when requests may now ask for no more than this many; given_up: the
// identifier of a value that is not asked any more; put_off: a group that failed, whose values wait
struct Event {
    bool fresh, plausible[group_max];
    Result result;
    Request asked, put_off;
    unsigned raw[group_max], nrc, limit, given_up, pace_ms;
    int value[group_max];
    long long took_ms;
    const char* error;
    const char* note;  // the reading paused, or goes on again
    const Engine* engine;  // set once, when it is clear which one it is
    unsigned index;        // what the DME gave for it, 0 when it did not say
    Event() : fresh(false), plausible(), result(bad_reply), asked(), put_off(), raw(), nrc(0), limit(0), given_up(0),
              pace_ms(0), value(), took_ms(0), error(0), note(0), engine(0), index(0) {}
};

class Session {
public:
    Session() : record_(), event_(), plan_(), ring_(), request_(), abandoned_(), failed_(), turn_(), status_(ok),
                refusals_(), refused_at_(), stored_(0), counter_raw_(), counters_seen_(0), proven_(0),
                pace_ms_(quick_gap_ms), pauses_(0), failed_nrc_(0), struck_(0), waits_(false), doubt_(false),
                stale_(false), paused_(false), heard_(false), engine_(0), nameless_(0), silent_(false), due_ms_(0) {}

    Status status() const { return status_; }
    const Request& wanted() const { return request_; }
    bool queued() const { return turn_.asked(); }
    const Record& record() const { return record_; }

    Event consume() {
        const Event now = event_;
        event_.fresh = false;
        event_.limit = event_.given_up = 0;
        event_.note = 0;
        event_.engine = 0;
        event_.put_off = Request();
        return now;
    }

    void fail(Status status, const char* error) {
        if (status_ != ok) return;
        status_ = status;
        event_.error = error;
        event_.asked = request_;
    }

    // a request not sent yet is withdrawn; one on the way is still waited for
    void cancel() {
        if (turn_.asked()) turn_.end();
    }

    // the panel is shown after a time in the background
    void renew() {
        plan_.renew(proven_);
        for (int i = 0; i < asked_items; ++i) refusals_[i] = 0;
        pauses_ = 0;
    }

    bool check(long long now);
    // load: the engine is at full load, where other values matter more
    bool queue(long long now, bool load);
    bool begin(long long now);
    void sent(bool success, long long now);
    void receive(const uint8_t* p, size_t size, long long now);
    // a frame that answers nothing asked pauses the reading, unless a read still waits for its answer
    void disturbed(const char* why, long long now);
    void take(long long now);

private:
    void answered(const Reply& reply, Result result, long long now);
    void identify(const Reply& reply, Result result);
    void settle(const Engine& engine, unsigned index);
    void refused(unsigned nrc);
    void blame(bool proven);
    void suspect(unsigned nrc);
    void unanswered(const char* why, long long now);
    void pause(const char* why, long long now);
    void shrink(unsigned asked, unsigned nrc);
    void drop(Item item);
    void abandon(long long now);
    void set(Item item, int value, long long now);
    void count(unsigned part, unsigned raw, long long now);
    void pair(unsigned second, long long now);
    void store(const Reply& reply, long long now);

    Record record_;
    Event event_;
    Plan plan_;
    Ring ring_;
    Request request_, abandoned_, failed_;
    Turn turn_;
    Status status_;
    unsigned refusals_[asked_items], refused_at_[asked_items];
    unsigned stored_;  // replies with values so far
    unsigned counter_raw_[knock_counters], counters_seen_;
    unsigned proven_, pace_ms_;  // the largest group answered; the pause between two reads
    unsigned pauses_;  // since the last value
    // failed_ got nothing: doubt_ while one value alone is to judge it, struck_ times so far, and it is asked again
    unsigned failed_nrc_, struck_;
    bool waits_;  // the last group that failed was put off, and no other has been answered since
    bool doubt_;
    bool stale_, paused_, heard_;  // heard_: a value since the start or the last pause
    // the engine, 0 until it is clear; how often the DME answered, but not that; silent_: ask for boost to see whether
    // it is awake at all
    const Engine* engine_;
    unsigned nameless_;
    bool silent_;
    long long due_ms_;  // before this no next request
};
}
#endif
