// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// a picture at a time: drawn, sent in pieces and confirmed
#include "director.hpp"

namespace hud {
int Director::step_of(int revs) {
    if (revs < 0) revs = 0;
    const int gap = revs > last_revs_ ? revs - last_revs_ : last_revs_ - revs;
    if (last_revs_ < 0 || revs >= 1500 || gap >= 60) last_revs_ = (revs + 25) / 50 * 50;
    return last_revs_ / 50 > last_step ? int(last_step) : last_revs_ / 50;
}

unsigned Director::draw(Time now, const Car& a) {
    if (now < next_) return unsigned(next_ - now) < 20 ? unsigned(next_ - now) : 20;
    const int step = step_of(a.revs);
    const bool road = a.step != 0;
    const bool same_road = road == with_road_ && (!road || !memcmp(&shown_, a.step, sizeof shown_));
    if (step == step_ && a.gear == gear_ && a.night == night_ && same_road) return 20;
    bytes_ = painter_.paint(step, a.gear, a.step, data_, a.night);
    total_ = (bytes_ + piece - 1) / piece;
    if (bytes_ > most_bytes + 4 || total_ > 30) return 200;
    step_ = step;
    gear_ = a.gear;
    with_road_ = road;
    night_ = a.night;
    if (road) memcpy(&shown_, a.step, sizeof shown_);
    pieces_ = 0;
    refused_ = false;
    sent_ = 0;
    since_ = now;
    next_ = now + pace_ms;
    phase_ = sending;
    return 0;
}

unsigned Director::send_piece(Time now) {
    if (refused_) return on_refusal(now);
    Order o;
    const int from = sent_ * piece, n = bytes_ - from < piece ? bytes_ - from : int(piece);
    const unsigned char head[] = {0, zone, 0, 0, 0, 0, 0x83, (unsigned char)(sent_ + 1), (unsigned char)total_, 0};
    o.block = drawing;
    o.op = 6;
    o.tx = 1;
    o.function = picture;
    o.length = sizeof head + n;
    memcpy(o.body, head, sizeof head);
    memcpy(o.body + sizeof head, data_ + from, n);
    if (!send(now, o)) return on_loss();
    if (++sent_ == total_) {
        phase_ = confirming;
        deadline_ = since_ + drawing_ms;
    }
    return 3;
}

unsigned Director::confirm(Time now) {
    if (refused_) return on_refusal(now);
    if (pieces_ != (2u << total_) - 2) return now < deadline_ ? 4 : on_silence(now);
    phase_ = waiting;
    return order(now, measure, zone, 0, drawing_ms) ? 4 : on_loss();
}

unsigned Director::await_drawing(Time now) {
    if (refused_ || outcome_ == no) return on_refusal(now);
    if (outcome_ == none) return now < deadline_ ? 4 : on_silence(now);
    const int ms = int(now - since_);
    awaited_ = 0;
    in_a_row_ = 0;
    ++pictures;
    total_ms += ms;
    if (ms > longest_ms) longest_ms = ms;
    if (pictures % 200 == 0) u_.report("drawings, and one on average in ms", pictures, total_ms / pictures);
    phase_ = ready;
    return 0;
}

unsigned Director::on_refusal(Time now) {
    awaited_ = 0;
    if (++in_a_row_ >= 3) return shut(now, ended, "the cluster has refused three pictures in a row");
    u_.report("picture refused", in_a_row_, sent_);
    step_ = -1;
    next_ = now + retry_ms;
    phase_ = ready;
    return 20;
}
}
