// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the reader's log: the first answer of each identifier, what goes wrong, and once a minute how fast the DME answers
#ifndef APPS_MY_DASHBOARD_READER_LOG_HPP
#define APPS_MY_DASHBOARD_READER_LOG_HPP
#include "apps/my-dashboard/reader/trouble.hpp"

namespace dme {
class Log {
public:
    explicit Log(Journal& journal) : trouble_(journal), seen_(), since_ms_(0), sum_ms_(0), longest_ms_(0), replies_(0),
                                     values_(0), largest_(0) {}

    void report(const Event& event, Status status, long long now) {
        if (event.note) fprintf(stderr, "nbt_dash %s\n", event.note);
        if (event.engine) fprintf(stderr, "nbt_dash engine %06X, %s\n", event.index, event.engine->name);
        const unsigned first = event.asked.count ? did(event.asked.item[0], event.asked.part[0]) : 0;
        if (status != ok) {
            fprintf(stderr, "nbt_dash ends with %d: %s; last asked for %04X, last refusal %02X\n", int(status),
                    event.error ? event.error : "no reason", first, event.nrc);
            return;
        }
        if (event.limit) fprintf(stderr, "nbt_dash asks for %u at a time now, refusal %02X\n", event.limit, event.nrc);
        if (event.given_up) fprintf(stderr, "nbt_dash %04X given up\n", event.given_up);
        trouble_.put_off(event);
        if (!event.fresh) return;
        time(event, now);
        if (event.result == value_reply) {
            values(event, now);
            return;
        }
        if (event.asked.count == 1) trouble_.follow(event, 0, false, now);
        if (unseen(event.asked, 0, refused)) fprintf(stderr, "nbt_dash %04X refused, %02X\n", first, event.nrc);
    }

private:
    // one line for each identifier and kind of answer: a value that fits, one that does not, a refusal
    enum Kind { fitting, odd, refused, kinds };
    enum { summary_ms = 60000 };

    bool unseen(const Request& asked, unsigned i, Kind kind) {
        bool& seen = seen_[kind][place(asked, i)];
        const bool first = !seen;
        seen = true;
        return first;
    }

    void values(const Event& event, long long now) {
        for (unsigned i = 0; i < event.asked.count; ++i) {
            trouble_.follow(event, i, event.plausible[i], now);
            if (!unseen(event.asked, i, event.plausible[i] ? fitting : odd)) continue;
            fprintf(stderr, "nbt_dash %04X gives %d%s from %u, after %lld ms\n",
                    did(event.asked.item[i], event.asked.part[i]), event.value[i],
                    event.plausible[i] ? "" : ", not believed,", event.raw[i], event.took_ms);
        }
    }

    void time(const Event& event, long long now) {
        if (!since_ms_) since_ms_ = now;
        ++replies_;
        sum_ms_ += event.took_ms;
        if (event.took_ms > longest_ms_) longest_ms_ = event.took_ms;
        if (event.result == value_reply) {
            values_ += event.asked.count;
            if (event.asked.count > largest_) largest_ = event.asked.count;
        }
        if (now - since_ms_ < summary_ms) return;
        fprintf(stderr, "nbt_dash %u replies with %u values, up to %u in one, in %lld ms, reply mean %lld ms, "
                "longest %lld ms, pause %u ms\n", replies_, values_, largest_, now - since_ms_, sum_ms_ / replies_,
                longest_ms_, event.pace_ms);
        since_ms_ = now;
        sum_ms_ = longest_ms_ = 0;
        replies_ = values_ = largest_ = 0;
    }

    Trouble trouble_;
    bool seen_[kinds][places];
    long long since_ms_, sum_ms_, longest_ms_;
    unsigned replies_, values_, largest_;
};
}
#endif
