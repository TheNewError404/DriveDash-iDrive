// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the record the DME reader publishes in RAM and the page reads back: per value a time and a number
#ifndef APPS_MY_DASHBOARD_DME_RECORD_HPP
#define APPS_MY_DASHBOARD_DME_RECORD_HPP
#include <stddef.h>
#include <stdio.h>
#include <string.h>

namespace dme {
// what the page writes after its clock: it goes on, at full load, behind another page, where time matters less, and
// at full load with the track mode chosen
enum Want { want_shown = 0, want_load = 1, want_rest = 2, want_track = 4 };
// what the turns of the values go by
enum Pace { pace_usual, pace_load, pace_track };

// absolute pressures in hPa, temperatures in Celsius, rail in bar, lambda in thousandths, fuel in 256ths, wastegate in
// percent open, battery in millivolts, angles in tenths of a degree, knock a count, slope in tenths of a percent uphill
enum Item {
    boost, boost_target, oil_pressure, intake_air, gearbox, ambient, exhaust, rail, lambda, lambda_target, fuel,
    rail_target, wastegate, battery, advance, knock, slope, asked_items,
    // worked out by the reader, cylinder by cylinder; nothing asks the DME for them
    retard_1 = asked_items, retard_2, retard_3, retard_4, retard_5, retard_6,
    // of the last two angles, read together: how far one stays behind the other, and its cylinder from 0
    behind, behind_who, items,
    // which engine this is, asked once and not published
    identity = items
};
enum { cylinders = 6, record_bytes = 704 };

// a value counts only for a while after it was read; the reads are slower without grouped requests
inline unsigned window_ms(int item) {
    static const unsigned all[items] = {2000, 8000, 15000, 45000, 70000, 120000, 30000, 14000, 8000, 8000, 300000,
                                        20000, 14000, 70000, 8000, 20000, 12000, 10000, 10000, 10000, 10000, 10000,
                                        10000, 10000, 10000};
    return all[item];
}

// times are monotonic milliseconds, zero while a value has not been read
struct Record {
    unsigned long long ms[items];
    int value[items];

    Record() {
        memset(ms, 0, sizeof ms);
        memset(value, 0, sizeof value);
    }

    // the length of the line, or -1 when it does not fit
    int format(char* line, size_t size) const {
        int used = snprintf(line, size, "D7");
        for (int i = 0; i < items && used > 0 && size_t(used) < size; ++i)
            used += snprintf(line + used, size - used, " %llu %d", ms[i], value[i]);
        if (used <= 0 || size_t(used) + 2 > size) return -1;
        line[used++] = '\n';
        line[used] = 0;
        return used;
    }

    bool parse(const char* line) {
        if (strncmp(line, "D7", 2)) return false;
        const char* p = line + 2;
        for (int i = 0; i < items; ++i) {
            int used = 0;
            if (sscanf(p, " %19llu %7d%n", ms + i, value + i, &used) != 2) return false;
            p += used;
        }
        return !strcmp(p, "\n");
    }
};
}
#endif
