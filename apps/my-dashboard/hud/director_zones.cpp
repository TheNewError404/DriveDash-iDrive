// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the zones of the cluster: turned on in order, and off again
#include "director.hpp"

namespace hud {
bool Director::order(Time now, unsigned function, unsigned zone_, int value, unsigned time) {
    Order o;
    o.block = function == open_guidance ? guidance : drawing;
    o.op = function == open_guidance ? status : 6;
    o.tx = 0;
    o.function = function;
    o.length = 0;
    if (function != open_guidance) {
        o.body[o.length++] = 0;
        o.body[o.length++] = (unsigned char)zone_;
    }
    if (function == show || function == open_guidance) o.body[o.length++] = (unsigned char)value;
    awaited_ = time ? function : 0;
    awaited_zone_ = zone_;
    outcome_ = none;
    deadline_ = now + time;
    return send(now, o);
}

bool Director::send(Time now, const Order& o) {
    if (!allowed(o)) return false;
    memory_.sent(o, now);
    return u_.send(o);
}

unsigned Director::open(Time now) {
    static const Item items[] = {{open_guidance, 0, 1}, {show, container, 0}, {show, spare, 0}, {clear, zone, 0},
                                 {show, panel, 1}, {show, zone, 1}, {measure, zone, 0}};
    enum { count = sizeof items / sizeof *items };
    if (awaited_ && outcome_ == none) return now < deadline_ ? 5 : halt(now, "the cluster does not answer");
    if (awaited_ && outcome_ == no && item_ >= count - 1)
        return shut(now, ended, "the cluster does not turn the zone on");
    awaited_ = 0;
    if (other_size_) return shut(now, ended, "the cluster has another head-up display");
    if (item_ == count) {
        phase_ = ready;
        step_ = -1;
        gear_ = 0;
        in_a_row_ = 0;
        return 0;
    }
    const Item& v = items[item_++];
    if (!order(now, v.function, v.zone, v.value, v.function == open_guidance ? 0 : answer_ms)) return on_loss();
    return 5;
}

const Director::Item* Director::closing_items(int& count) {
    static const Item items[] = {{show, panel, 0}, {show, zone, 0}, {clear, zone, 0}, {show, container, 0},
                                 {open_guidance, 0, 0}};
    count = sizeof items / sizeof *items;
    return items;
}

unsigned Director::shut(Time, Phase after, const char* why) {
    u_.report(why, pictures, 0);
    if (after == ended) reason_ = why;
    after_ = after;
    phase_ = closing;
    item_ = 0;
    awaited_ = 0;
    return 0;
}

unsigned Director::close_down(Time now) {
    int count;
    const Item* items = closing_items(count);
    if (awaited_ && outcome_ == none && now < deadline_) return 5;
    const bool mute = awaited_ && outcome_ == none;
    awaited_ = 0;
    if (item_ < count) {
        const Item& v = items[item_++];
        const bool answered = !mute && v.function != open_guidance;
        if (!order(now, v.function, v.zone, v.value, answered ? closing_ms : 0)) return on_loss();
        return 30;
    }
    phase_ = after_;
    running_since_ = 0;
    others_.fresh();
    return 20;
}

unsigned Director::halt(Time now, const char* why) {
    u_.report(why, pictures, 1);
    reason_ = why;
    phase_ = silent;
    item_ = 0;
    awaited_ = 0;
    deadline_ = now + silence_ms;
    return 100;
}

unsigned Director::cleanup(Time now) {
    int count;
    const Item* items = closing_items(count);
    if (now < deadline_) return 50;
    if (item_ == 2 * count) return finish(reason_);
    const Item& v = items[item_ % count];
    if (!order(now, v.function, v.zone, v.value, 0)) return on_loss();
    deadline_ = ++item_ == count ? now + silence_ms : now + 30;
    return 30;
}
}
