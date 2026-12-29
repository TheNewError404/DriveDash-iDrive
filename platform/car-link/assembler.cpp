// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// segments belong together when every field of their route is equal, as in the car's own MOST client
#include "platform/car-link/wire.hpp"

namespace car {
namespace {

bool sameRoute(const Message& a, const Message& b) {
    return a.to == b.to && a.from == b.from && a.block == b.block && a.instance == b.instance &&
           a.function == b.function && a.operation == b.operation && a.tag == b.tag;
}

}

void Assembler::drop(size_t at) {
    open_.erase(open_.begin() + at);
    ++dropped_;
}

void Assembler::expire(long long now_ms) {
    for (size_t i = open_.size(); i-- > 0;)
        if (now_ms - open_[i].at_ms > wait_ms) drop(i);
}

bool Assembler::add(const Frame& frame, long long now_ms, Message& whole) {
    expire(now_ms);
    const Message& part = frame.message;
    size_t at = 0;
    while (at < open_.size() && !sameRoute(open_[at], part)) ++at;
    const bool known = at < open_.size();
    if (frame.value == first_segment) {
        if (known) drop(at);
        else if (open_.size() >= most_open) drop(0);
        open_.push_back(part);
        open_.back().at_ms = now_ms;
        return false;
    }
    if (!known) {
        ++dropped_;
        return false;
    }
    Message& m = open_[at];
    if (part.data.size() + m.data.size() > most_bytes) {
        drop(at);
        return false;
    }
    m.data.insert(m.data.end(), part.data.begin(), part.data.end());
    m.at_ms = now_ms;
    if (frame.value != last_segment) return false;
    whole = m;
    open_.erase(open_.begin() + at);
    return true;
}

}
