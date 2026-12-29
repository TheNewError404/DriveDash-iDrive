// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one line of the page's log for every run, with what tells how precise it can be
#ifndef APPS_MY_DASHBOARD_PAGE_RUN_NOTES_HPP
#define APPS_MY_DASHBOARD_PAGE_RUN_NOTES_HPP
#include "apps/my-dashboard/chrono/chrono.hpp"
#include "platform/hmi-page/files.hpp"

namespace dash {
class RunNotes {
public:
    RunNotes() : began_(0), pedal_(0), g_(0), highest_(0) {}

    void follow(const chrono::Watch& watch, const chrono::Moment& m, chrono::Mode before) {
        char line[160];
        if (m.gas >= highest_ + 10) {
            highest_ = m.gas;
            snprintf(line, sizeof line, "chrono: pedal reached %d", m.gas);
            hmi::note(line);
        }
        const chrono::Mode now = watch.live();
        if (now != chrono::idle && before == chrono::idle) {
            began_ = m.ms;
            pedal_ = g_ = 0;
        }
        if (now != chrono::idle || before != chrono::idle) {
            if (m.gas > pedal_) pedal_ = m.gas;
            const int g = m.along == chrono::none ? 0 : before == chrono::braking ? -m.along : m.along;
            if (g > g_) g_ = g;
        }
        if (now != chrono::idle || before == chrono::idle) return;
        const chrono::Run& r = watch.run();
        int count = 0;
        unsigned gap = 0;
        const chrono::Trace& t = watch.trace();
        for (int i = 1; i < t.count(); ++i) {
            if (t.at(i).ms < began_) continue;
            ++count;
            if (t.at(i).ms - t.at(i - 1).ms > gap) gap = t.at(i).ms - t.at(i - 1).ms;
        }
        snprintf(line, sizeof line, "chrono: %s %d-%d length %d, timed %d as %d verdict %d slope %d, %d speeds, "
                 "gap %u ms, pedal %d, g %d", before == chrono::pulling ? "pull" : "braking", r.from, r.to, r.length,
                 r.head, r.value, r.verdict, r.slope, count, gap, pedal_, g_);
        hmi::note(line);
    }

private:
    unsigned began_;
    int pedal_, g_, highest_;
};
}
#endif
