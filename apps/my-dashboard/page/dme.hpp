// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the DME values the reader publishes, and the demand that keeps it reading while the page is shown
#ifndef APPS_MY_DASHBOARD_PAGE_DME_HPP
#define APPS_MY_DASHBOARD_PAGE_DME_HPP
#include "apps/my-dashboard/dme_record.hpp"
#include "apps/my-dashboard/page/numbers.hpp"
#include "apps/my-dashboard/ram_files.h"
#include "platform/exchange/exchange.hpp"

namespace dash {
// who the values are for: the page, or another page behind which they are kept
enum Demand { demand_shown, demand_rest };

class Dme {
public:
    Dme() : record_(), now_(0) {}

    void clear() { record_ = dme::Record(); }

    // every page tick: asks for more, with what matters at full load first, and takes the newest record; behind
    // another page the reader may take its time
    void tick(uint64_t now, bool load, Demand demand) {
        now_ = now;
        const int more = (load ? dme::want_load : 0) + (demand == demand_rest ? dme::want_rest : 0);
        ask(now, dme::want_shown + more);
        take();
    }

    // a value is shown only for a while after it was read; the reads are slower without grouped requests
    Value item(dme::Item i) const {
        static const unsigned window_ms[dme::items] = {2000, 8000, 15000, 45000, 70000, 120000, 30000, 14000, 8000,
                                                       8000, 300000, 20000, 14000, 70000, 8000, 20000, 12000, 10000,
                                                       10000, 10000, 10000, 10000, 10000, 10000, 10000};
        return recent(now_, record_.ms[i], window_ms[i]) ? Value(record_.value[i]) : Value();
    }

    // when the value was read, for a cylinder's retard the oldest of the angles behind it
    uint64_t stamp(dme::Item i) const { return uint64_t(record_.ms[i]); }

    // when the newest value of any kind was read, 0 before the first
    uint64_t heard() const {
        uint64_t newest = 0;
        for (int i = 0; i < dme::items; ++i)
            if (uint64_t(record_.ms[i]) > newest) newest = record_.ms[i];
        return newest;
    }

    // the reader answers several times a second, so one recent reply of any value means it is alive
    bool live() const {
        for (int i = 0; i < dme::items; ++i)
            if (recent(now_, record_.ms[i], 3000)) return true;
        return false;
    }

private:
    static void ask(uint64_t now, int want) {
        char line[24];
        const int size = snprintf(line, sizeof line, "%llu %d\n", (unsigned long long)now, want);
        publish(RAM_DME_WANT, RAM_DME_WANT ".tmp", line, size);
    }

    void take() {
        char line[dme::record_bytes];
        if (!read_record(RAM_DME_VALUES, line, sizeof line)) return;
        dme::Record next;
        if (!next.parse(line)) return;
        record_ = next;
        // the reader can have read after the tick took its clock
        for (int i = 0; i < dme::items; ++i)
            if (uint64_t(record_.ms[i]) > now_) now_ = record_.ms[i];
    }

    dme::Record record_;
    uint64_t now_;
};
}
#endif
