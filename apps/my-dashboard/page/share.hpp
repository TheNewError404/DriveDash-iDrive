// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what the car does in this tick in a volatile file, for a program that draws in the head-up display or keeps the drive
#ifndef APPS_MY_DASHBOARD_PAGE_SHARE_HPP
#define APPS_MY_DASHBOARD_PAGE_SHARE_HPP
#include "apps/my-dashboard/page/dme.hpp"
#include "apps/my-dashboard/page/motion.hpp"
#include "apps/my-dashboard/page/records.hpp"
#include "apps/my-dashboard/ram_files.h"

namespace dash {
// the letter or the number on the panel, a minus for an unknown gear
inline char gear_letter(unsigned gear) {
    if (gear == gear_neutral) return 'N';
    if (gear == gear_reverse) return 'R';
    if (gear == gear_park) return 'P';
    return gear >= gear_first && gear < gear_first + 8 ? char('1' + gear - gear_first) : '-';
}

// one line: the page's clock in ms, rpm, gear and km/h, with -1 for a missing number; then pedal in percent, brake,
// lateral and longitudinal thousandths of g, Nm, coolant and oil in Celsius, with a minus for a missing one
inline void share(uint64_t now, const Readings& live, const Motion& car) {
    const Value more[] = {car.throttle(), car.brake(), car.lateral(), car.longitudinal(), live.torque, live.coolant,
                          live.oil};
    char line[160];
    int size = snprintf(line, sizeof line, "%llu %d %c %d", (unsigned long long)now,
                        live.rpm.valid ? live.rpm.value : -1, gear_letter(car.gear()),
                        live.speed.valid ? live.speed.value : -1);
    for (unsigned i = 0; i < sizeof more / sizeof *more; ++i)
        size += snprintf(line + size, sizeof line - size, more[i].valid ? " %d" : " -", more[i].value);
    line[size++] = '\n';
    publish(RAM_HUD_FEED, RAM_HUD_FEED ".tmp", line, size);
}
}
#endif
