// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the talk with the instrument cluster: the orders that may be sent, and whose messages pass by
#ifndef APPS_MY_DASHBOARD_HUD_CLUSTER_HPP
#define APPS_MY_DASHBOARD_HUD_CLUSTER_HPP
#include <string.h>

namespace hud {
typedef unsigned long long Time;  // milliseconds

enum { cluster = 0x0101, drawing = 0x82, guidance = 0x52 };
enum { zone = 19, spare = 20, panel = 16, container = 1 };
enum { show = 0x204, clear = 0x220, measure = 0xC04, picture = 0xC05, open_guidance = 0x276 };
enum { result_ok = 0xD, status = 0xC };

struct Order {
    unsigned block, op, tx, function, length;
    unsigned char body[448];
};

struct Message {
    Time when;
    unsigned from, to, function, op, length;
    unsigned char body[24];  // the first bytes
};

// the answer to measure holds the zone and its size; another size is another head-up display
inline bool other_size(const Message& m) {
    static const unsigned char ours[] = {0, zone, 0, 250, 0, 116};
    return m.function == measure && m.op == result_ok && (m.length < 6 || memcmp(m.body, ours, sizeof ours));
}

// the cluster gets these orders only, and only for our own zones
inline bool allowed(const Order& o) {
    const unsigned char* c = o.body;
    if (o.block == guidance) return o.function == open_guidance && o.op == status && o.length == 1 && c[0] < 2;
    if (o.block != drawing || o.op != 6 || o.tx > 1 || o.length < 2 || c[0]) return false;
    const bool ours = c[1] == zone || c[1] == spare;
    if (o.function == show) return o.length == 3 && c[2] < 2 && (ours || c[1] == panel || (c[1] == container && !c[2]));
    if (o.function == clear || o.function == measure) return o.length == 2 && ours;
    return o.function == picture && c[1] == zone && o.length > 10 && o.length <= 448;
}

// on a 6WA a confirmation repeats the order but may go to another address of iDrive: its content tells
class Memory {
public:
    enum { count = 64, valid_ms = 20000 };
    Memory() : next_(0) { memset(kept_, 0, sizeof kept_); }

    void sent(const Order& o, Time now) {
        Entry& u = kept_[next_++ % count];
        u.when = now;
        u.function = o.function;
        u.length = o.length < sizeof u.body ? o.length : unsigned(sizeof u.body);
        memcpy(u.body, o.body, u.length);
    }

    bool is_ours(const Message& m, unsigned own) const {
        if (m.to == own) return true;
        for (int i = 0; i < count; ++i) {
            const Entry& u = kept_[i];
            if (!u.when || u.function != m.function || m.when > u.when + valid_ms) continue;
            if (m.op != result_ok) return true;
            const unsigned n = m.function == measure ? 2 : m.length < u.length ? m.length : u.length;
            if (!memcmp(u.body, m.body, n)) return true;
        }
        return false;
    }

private:
    struct Entry {
        Time when;
        unsigned function, length;
        unsigned char body[24];
    };
    Entry kept_[count];
    unsigned next_;
};

// who else draws in the head-up display: orders at the same moment count once
class Others {
public:
    enum { window_ms = 20000, together_ms = 200 };
    Others() : last_(0), earlier_(0), fresh_(false) {}

    static bool draws(unsigned f) {
        return f == show || f == 0x20E || f == 0x210 || f == 0x21D || f == clear || f == 0x227 || f == picture;
    }
    void seen(Time now) {
        if (last_ && now < last_ + together_ms) return;
        earlier_ = last_;
        last_ = now;
        fresh_ = true;
    }
    bool fresh() {
        const bool n = fresh_;
        fresh_ = false;
        return n;
    }
    bool insist(Time now) const { return earlier_ && now < earlier_ + window_ms; }
    bool anyone(Time now) const { return last_ && now < last_ + window_ms; }
    void forget() { last_ = earlier_ = 0; }

private:
    Time last_, earlier_;
    bool fresh_;
};
}
#endif
