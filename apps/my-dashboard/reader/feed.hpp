// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the page's line about the car, as page/share.hpp writes it, in the form of a drive's row
#ifndef APPS_MY_DASHBOARD_READER_FEED_HPP
#define APPS_MY_DASHBOARD_READER_FEED_HPP
#include "apps/my-dashboard/ram_files.h"
#include "apps/my-dashboard/reader/ram.hpp"

namespace dme {
// false without a fresh line; car gets it without its clock, each value after a comma and nothing for a missing one
inline bool car_line(long long now, char (&car)[160]) {
    char line[160];
    if (!read_record(RAM_HUD_FEED, line, sizeof line)) return false;
    char* rest = 0;
    const long long written = strtoll(line, &rest, 10);
    if (written <= 0 || written > now + 200 || now - written > 1500) return false;
    unsigned used = 0;
    for (const char* p = rest; *p && *p != '\n'; ++p) {
        const bool alone = p[1] == ' ' || p[1] == '\n';
        if (*p == ' ') car[used++] = ',';
        else if (*p != '-' || !alone) car[used++] = *p;
    }
    car[used] = 0;
    return used;
}
}
#endif
