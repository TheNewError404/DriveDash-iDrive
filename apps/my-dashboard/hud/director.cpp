// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// when the bar comes on, stays and goes off
#include "director.hpp"

namespace hud {
void Director::hears(const Message& m) {
    if (m.from == cluster && m.function == 0x203 && m.op == result_ok) reborn_ = true;
    const bool refusal = m.op == 9 || m.op == 0xF;
    if (m.from == cluster && (m.op == result_ok || refusal) && memory_.is_ours(m, own_)) {
        if (m.function == picture) {
            if (refusal) refused_ = true;
            else if (m.length >= 4 && m.body[1] == zone && m.body[3] >= 1 && m.body[3] <= 30)
                pieces_ |= 1u << m.body[3];
        }
        if (awaited_ == measure && other_size(m)) other_size_ = true;
        if (awaited_ == m.function && (refusal || m.length < 2 || m.body[1] == awaited_zone_))
            outcome_ = refusal ? no : yes;
    } else if (Others::draws(m.function)) {
        if (m.from == cluster ? m.op == result_ok : m.from != own_ && m.op <= 8) others_.seen(m.when);
    }
}

unsigned Director::tick(Time now, const Car& a) {
    if (!began_) began_ = data_at_ = now;
    engine(now, a);
    if (active()) {
        if (reborn_) return halt(now, "the cluster has started over");
        if (others_.fresh() && !others(now)) return 20;
        if (stop_ || !running(now)) return shut(now, stop_ ? ended : resting, stop_ ? "closed" : "engine off");
    }
    switch (phase_) {
        case resting: return rest(now);
        case opening: return open(now);
        case ready: return draw(now, a);
        case sending: return send_piece(now);
        case confirming: return confirm(now);
        case waiting: return await_drawing(now);
        case closing: return close_down(now);
        case silent: return cleanup(now);
        case ended: break;
    }
    return 100;
}

void Director::engine(Time now, const Car& a) {
    if (a.revs >= 0) data_at_ = now;
    if (a.revs >= 400) {
        if (!running_since_) running_since_ = now;
        zero_since_ = 0;
    } else {
        if (!zero_since_) zero_since_ = now;
        if (!active()) running_since_ = 0;
    }
}

unsigned Director::rest(Time now) {
    if (stop_) return finish("closed");
    if (reborn_) {
        // zones made anew at the start are normal: wait until whoever made them is done
        reborn_ = false;
        others_.seen(now);
    }
    if (!running_since_ || now < running_since_ + running_ms) return 100;
    if (others_.fresh() || others_.anyone(now)) {
        // someone else still draws: wait, unless it is Android Auto
        if (!android_stopped()) return reason_ ? finish(reason_) : 5000;
    } else if (!android_stopped() && reason_) return finish(reason_);
    item_ = 0;
    phase_ = opening;
    awaited_ = 0;
    u_.report("bar on", 0, 0);
    return 20;
}

bool Director::android_stopped() {
    const int android = u_.stop_android();
    if (android < 0) reason_ = "Android Auto keeps restarting its drawing";
    if (android <= 0) return false;
    u_.report("drawing of Android Auto stopped", 0, 0);
    others_.forget();
    return true;
}

bool Director::others(Time now) {
    if (android_stopped() || (!reason_ && !others_.insist(now))) return true;
    if (reason_) shut(now, ended, reason_);
    else shut(now, resting, "someone else draws, giving way");
    return false;
}

unsigned Director::on_silence(Time now) {
    if (zero_since_ || now > data_at_ + 1000) return shut(now, resting, "engine off");
    return halt(now, "the cluster does not answer");
}

unsigned Director::finish(const char* why) {
    reason_ = why;
    phase_ = ended;
    return 0;
}
}
