// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the exchange with the DME: one request on its way, its deadline and the frames that come back
#include "apps/my-dashboard/reader/session.hpp"

namespace dme {
// false once the reading has ended; no answer in time gives one request up, a call that does not come back ends it
bool Session::check(long long now) {
    if (now < 0) fail(local_error, "no clock");
    if (status_ == ok && turn_.overdue(now)) {
        if (turn_.handing()) fail(exchange_error, "sending does not return");
        else if (turn_.asked()) fail(exchange_error, "nobody sends");
        else abandon(now);
    }
    return status_ == ok;
}

bool Session::queue(long long now, Pace pace) {
    if (!check(now) || !turn_.idle() || now < due_ms_) return false;
    if (engine_ && engine_->kind == unknown) return false;
    if (!engine_) {
        request_ = Request();
        request_.add(silent_ ? boost : identity);
    } else if (doubt_) {
        // one value alone shows whether the DME answers at all
        request_ = Request();
        request_.add(boost);
    } else {
        stale_ = false;
        if (struck_) {
            request_ = failed_;
        } else if (!plan_.next(request_, pace)) {
            fail(exchange_error, "no value left to read");
            return false;
        }
    }
    turn_.ask(now);
    return true;
}

bool Session::begin(long long now) {
    const bool goes = check(now) && turn_.asked();
    if (goes) turn_.leave(now);
    return goes;
}

void Session::sent(bool success, long long now) {
    if (!check(now)) return;
    if (!success || !turn_.handing()) fail(link_error, "sending failed");
    turn_.handed();
}

// the next read may follow once the reply is there and the call that sent it has returned
void Session::take(long long now) {
    if (!check(now) || !turn_.complete()) return;
    turn_.end();
    const long long earliest = now + pace_ms_ + 1;
    if (due_ms_ < earliest) due_ms_ = earliest;
}

void Session::receive(const uint8_t* p, size_t size, long long now) {
    if (!check(now)) return;
    Reply reply;
    // the late reply to a read given up, a value or a refusal, answers nothing asked now
    if (stale_) {
        const bool late = decode(abandoned_, p, size, reply) == value_reply;
        if (late || !turn_.out()) {
            stale_ = false;
            // a group that was only slow counts as failed once and is not cut yet
            if (late && doubt_ && !struck_) {
                struck_ = 1;
                doubt_ = false;
            }
            return;
        }
    }
    if (!turn_.out() || turn_.answered()) {
        disturbed("unexpected reply", now);
        return;
    }
    const Result result = decode(request_, p, size, reply);
    if (result == pending_reply) {
        turn_.extend();
        return;
    }
    turn_.answer();
    stale_ = false;
    // neither a value nor a refusal of the DME: nothing tells that it got the request
    if (result == bad_reply) unanswered("bad reply", now);
    else answered(reply, result, now);
}

// while a read waits for its answer the frame is left alone: the reply or the deadline decides
void Session::disturbed(const char* why, long long now) {
    if (check(now) && (!turn_.out() || turn_.answered())) pause(why, now);
}

// its reply can still come later, so the next request waits for as long as a slow one may take
void Session::abandon(long long now) {
    abandoned_ = request_;
    stale_ = true;
    turn_.end();
    due_ms_ = now + pending_ms - reply_ms;
    unanswered("timeout", now);
}
}
