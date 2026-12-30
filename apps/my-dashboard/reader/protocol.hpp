// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// read requests (service 0x22 only) and their replies over the MOST tunnel
#ifndef APPS_MY_DASHBOARD_READER_PROTOCOL_HPP
#define APPS_MY_DASHBOARD_READER_PROTOCOL_HPP
#include "apps/my-dashboard/reader/values.hpp"
#include <vector>

namespace dme {
enum Result { value_reply, pending_reply, refused_reply, bad_reply };
// the identifiers of one request; part numbers the places in the firing order and the knock counters
struct Request {
    Item item[group_max];
    unsigned part[group_max], count;
    Request() : item(), part(), count(0) {}

    void add(Item next, unsigned index = 0) {
        if (count >= group_max) return;
        item[count] = next;
        part[count++] = index;
    }

    bool holds(Item wanted) const {
        for (unsigned i = 0; i < count; ++i)
            if (item[i] == wanted) return true;
        return false;
    }
};

inline std::vector<uint8_t> encode(const Request& wanted) {
    const unsigned length = 1 + 2 * wanted.count;
    const uint8_t head[] = {0x63, 0xF0, 0x31, 0x01, 0x0F, 0x0B, 0x12, uint8_t(length >> 8), uint8_t(length), 0x22};
    std::vector<uint8_t> bytes(head, head + sizeof head);
    for (unsigned i = 0; i < wanted.count; ++i) {
        const unsigned id = did(wanted.item[i], wanted.part[i]);
        bytes.push_back(uint8_t(id >> 8));
        bytes.push_back(uint8_t(id));
    }
    return bytes;
}

struct Reply {
    unsigned raw[group_max], nrc;
    Reply() : raw(), nrc(0) {}
};

// a message read from its beginning; what goes beyond its end is noted, and reads as 0
class Bytes {
public:
    Bytes(const uint8_t* first, size_t size) : at_(first), left_(first ? size : 0), short_(false) {}

    unsigned one() {
        if (!left_) {
            short_ = true;
            return 0;
        }
        --left_;
        return *at_++;
    }
    unsigned two() {
        const unsigned high = one();
        return high * 256 + one();
    }
    size_t left() const { return left_; }
    bool whole() const { return !left_ && !short_; }

private:
    const uint8_t* at_;
    size_t left_;
    bool short_;
};

enum { by_head_unit = 0xF063, routine_done = 0x71, refusal = 0x7F, values_follow = 0x62, wait_for_it = 0x78 };

// every identifier answered in the order asked; a grouped reply that leaves one out is not accepted
inline Result answers(const Request& wanted, Bytes& dme, Reply& out) {
    for (unsigned i = 0; i < wanted.count; ++i) {
        if (dme.two() != did(wanted.item[i], wanted.part[i])) return bad_reply;
        for (unsigned byte = 0; byte < width(wanted.item[i]); ++byte) out.raw[i] = out.raw[i] * 256 + dme.one();
    }
    return dme.whole() ? value_reply : bad_reply;
}

// the head unit wraps the DME's answer in the one of its own routine; a reply carries no request number, so it has
// to fit the request that is waiting
inline Result decode(const Request& wanted, const uint8_t* p, size_t size, Reply& out) {
    out = Reply();
    Bytes message(p, size);
    if (message.two() != by_head_unit) return bad_reply;
    const unsigned kind = message.one();
    if (kind == refusal) {
        // by the head unit itself: nothing reached the DME
        if (message.one() != 0x31) return bad_reply;
        out.nrc = message.one();
        return message.whole() && out.nrc == wait_for_it ? pending_reply : bad_reply;
    }
    if (kind != routine_done || message.one() != 1 || message.two() != 0x0F0B) return bad_reply;
    if (message.one() != 0x12) return bad_reply;
    if (message.two() != message.left()) return bad_reply;
    const unsigned answer = message.one();
    if (answer == values_follow) return answers(wanted, message, out);
    if (answer != refusal || message.one() != 0x22) return bad_reply;
    out.nrc = message.one();
    if (!message.whole()) return bad_reply;
    return out.nrc == wait_for_it ? pending_reply : refused_reply;
}
}
#endif
