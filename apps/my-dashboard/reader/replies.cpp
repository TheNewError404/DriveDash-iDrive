// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what an answer or the lack of one means: the pauses, the values given up and the step down to single reads
#include "apps/my-dashboard/reader/session.hpp"

namespace dme {
// a DME that answers three times, but not this question, is taken for the one of the first car
void Session::identify(const Reply& reply, Result result) {
    const bool named = !silent_ && result == value_reply;
    silent_ = false;
    pauses_ = 0;
    if (named) return settle(find_engine(reply.raw[0]), reply.raw[0]);
    unsigned count;
    if (++nameless_ >= nameless_limit) settle(*engines(count), 0);
}

void Session::settle(const Engine& engine, unsigned index) {
    engine_ = event_.engine = &engine;
    event_.index = index;
    if (engine.kind == unknown) return;
    kind() = engine.kind;
    ring_.fit(engine.cylinders);
    plan_.fit(engine.cylinders);
}

void Session::answered(const Reply& reply, Result result, long long now) {
    if (!engine_) return identify(reply, result);
    event_.fresh = true;
    event_.asked = request_;
    event_.result = result;
    event_.nrc = reply.nrc;
    event_.took_ms = now - turn_.since();
    event_.pace_ms = pace_ms_;
    if (paused_) event_.note = "reading again";
    paused_ = false;
    // a value read alone, so the group given up before is the reason: judged on its third failure in a row when that
    // size has been answered before, else on the second, or on the first once values have come
    if (doubt_ && result == value_reply) {
        const bool proven = failed_.count <= proven_;
        if (++struck_ >= (proven ? 3u : heard_ ? 1u : 2u)) blame(proven);
    }
    doubt_ = false;
    if (result == value_reply) store(reply, now);
    else refused(reply.nrc);
}

// some refusals name the request itself; the others are judged by one value alone
void Session::refused(unsigned nrc) {
    const unsigned format = 0x13, too_long = 0x14, out_of_range = 0x31;
    if (request_.count == 1) {
        // it counts only when another value came since the last one: a DME that refuses everything is not ready, and
        // one that has given the value before knows it
        const Item item = request_.item[0];
        if (nrc != out_of_range || refused_at_[item] == stored_ || plan_.known(item)) return;
        refused_at_[item] = stored_;
        if (++refusals_[item] >= refusal_limit) drop(item);
    } else if ((nrc == format || nrc == too_long) && request_.count > proven_) {
        shrink(request_.count, nrc);
    } else {
        suspect(nrc);
    }
}

void Session::suspect(unsigned nrc) {
    doubt_ = true;
    failed_ = request_;
    failed_nrc_ = nrc;
}

// after a group, one read alone tells whether the DME is there; a single read with nothing means it is not
void Session::unanswered(const char* why, long long now) {
    if (!engine_ && !silent_) {
        silent_ = true;
        return;
    }
    silent_ = false;
    // values had come before, so the pace may be the reason
    if (heard_) pace_ms_ = gap_ms;
    if (request_.count > 1) {
        suspect(0);
        return;
    }
    doubt_ = false;
    pause(why, now);
}

void Session::pause(const char* why, long long now) {
    due_ms_ = now + (++pauses_ > asleep_after ? asleep_ms : quiet_ms);
    if (!paused_) event_.note = why;
    paused_ = true;
    heard_ = false;
}

// a size that works fails for one of its values, and a new one for its length; values that have all come before are
// only put off, unless the next group fails as well: then the DME takes this size no more
void Session::blame(bool proven) {
    const int item = proven ? plan_.stranger(failed_) : -1;
    if (item < 0 && (!proven || waits_)) {
        shrink(failed_.count, 0);
        return;
    }
    struck_ = 0;
    if (item >= 0) {
        drop(Item(item));
        return;
    }
    waits_ = true;
    plan_.put_off(failed_);
    event_.put_off = failed_;
    event_.nrc = failed_nrc_;
}

void Session::drop(Item item) {
    plan_.drop(item);
    event_.given_up = spec(item).did;
}

void Session::shrink(unsigned asked, unsigned nrc) {
    plan_.shrink(asked);
    struck_ = 0;
    waits_ = false;
    event_.limit = plan_.limit();
    event_.nrc = nrc;
}
}
