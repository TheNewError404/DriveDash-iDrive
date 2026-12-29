// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// car values that the panel does not show: every change goes to the page's log, to find out what their numbers mean
#ifndef APPS_MY_DASHBOARD_PAGE_PROBE_HPP
#define APPS_MY_DASHBOARD_PAGE_PROBE_HPP
#include "apps/my-dashboard/page/feeds.hpp"
#include "platform/hmi-page/files.hpp"
#include <stdio.h>
#include <string.h>

namespace dash {
class Probe {
public:
    Probe() : lines_(0) { memset(last_, 0, sizeof last_); }

    void deliver(unsigned feed, const char* text) {
        const unsigned i = feed - feed_probe;
        if (i >= unsigned(count) || !text || lines_ >= max_lines) return;
        char now[text_bytes];
        snprintf(now, sizeof now, "%s", text);
        if (!strcmp(now, last_[i])) return;
        memcpy(last_[i], now, sizeof now);
        char line[text_bytes + 48];
        snprintf(line, sizeof line, "probe %s %s", feeds[feed].property, now);
        hmi::note(line);
        ++lines_;
    }

private:
    enum { count = feeds_end - feed_probe, text_bytes = 96, max_lines = 200 };
    char last_[count][text_bytes];
    int lines_;
};
}
#endif
