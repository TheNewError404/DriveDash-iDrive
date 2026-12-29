// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// a value that had come and then fails: a line when it begins and one when it is back, in the log and the register
#ifndef APPS_MY_DASHBOARD_READER_TROUBLE_HPP
#define APPS_MY_DASHBOARD_READER_TROUBLE_HPP
#include "apps/my-dashboard/reader/journal.hpp"
#include "apps/my-dashboard/reader/session.hpp"
#include <stdarg.h>

namespace dme {
// a number for each identifier
enum { places = advance + cylinders + knock_counters };

inline unsigned place(const Request& asked, unsigned i) {
    const unsigned part = asked.part[i];
    if (asked.item[i] < advance) return asked.item[i];
    return advance + (asked.item[i] == knock ? cylinders + part : part);
}

class Trouble {
public:
    explicit Trouble(Journal& journal) : journal_(journal), cases_(), groups_(0) {}

    void follow(const Event& event, unsigned i, bool fine, long long now) {
        Case& c = cases_[place(event.asked, i)];
        const unsigned id = did(event.asked.item[i], event.asked.part[i]);
        if (fine) {
            if (c.times && c.lines++ < most_lines)
                keep("DME %04X back after %u bad answers in %lld s", id, c.times, (now - c.since_ms) / 1000);
            c.times = 0;
            c.good = true;
        } else if (c.good && !c.times++) {
            c.since_ms = now;
            if (c.lines++ >= most_lines) return;
            if (event.result == refused_reply) keep("DME %04X refused, nrc=%02X", id, event.nrc);
            else keep("DME %04X out of its range, raw=%u", id, event.raw[i]);
        }
    }

    // a group that failed three times while boost alone came: its values are asked again later, in other groups
    void put_off(const Event& event) {
        const Request& group = event.put_off;
        if (!group.count || groups_++ >= most_lines) return;
        char ids[group_max * 5 + 1] = "";
        for (unsigned i = 0; i < group.count; ++i)
            snprintf(ids + 5 * i, sizeof ids - 5 * i, "%04X ", did(group.item[i], group.part[i]));
        keep("DME %snot answered together, nrc=%02X", ids, event.nrc);
    }

private:
    enum { most_lines = 10 };  // for each identifier, so that one of them cannot fill the register
    struct Case {
        bool good;
        unsigned times, lines;
        long long since_ms;
    };

    void keep(const char* format, ...) __attribute__((format(printf, 2, 3))) {
        char text[80];
        va_list list;
        va_start(list, format);
        vsnprintf(text, sizeof text, format, list);
        va_end(list);
        fprintf(stderr, "nbt_dash %s\n", text);
        journal_.note(text);
    }

    Journal& journal_;
    Case cases_[places];
    unsigned groups_;
};
}
#endif
