// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what the reader shares with the page and with other apps: the clock, the locks, and who wants values
#ifndef APPS_MY_DASHBOARD_READER_RAM_HPP
#define APPS_MY_DASHBOARD_READER_RAM_HPP
#include "apps/my-dashboard/dme_record.hpp"
#include "apps/my-dashboard/ram_files.h"
#include "platform/exchange/exchange.hpp"
#include <stdlib.h>
#include <time.h>

namespace dme {
// since the head unit's start, as the page counts too; -1 without a clock
inline long long clock_ms() {
    timespec t;
    return clock_gettime(CLOCK_MONOTONIC, &t) == 0 ? t.tv_sec * 1000LL + t.tv_nsec / 1000000 : -1;
}

// for as long as this program runs: the file is never closed, because that would give the lock back
inline bool take_lock(const char* path) {
    struct flock whole;
    memset(&whole, 0, sizeof whole);
    whole.l_type = F_WRLCK;
    const int file = open(path, O_CREAT | O_WRONLY, 0644);
    if (file == -1) return false;
    if (fcntl(file, F_SETLK, &whole) == 0) return true;
    close(file);
    return false;
}

// what the page asks for: wanted while it goes on, load while the engine is at full load, track when the driver chose
// that mode, rest while another page is shown
struct Demand {
    bool wanted, load, track, rest;
    Demand() : wanted(false), load(false), track(false), rest(false) {}
    Pace pace() const { return !load ? pace_usual : track ? pace_track : pace_load; }
};

// the page writes its clock and what it wants on every tick
inline Demand demand(long long now) {
    enum { recent_ms = 500 };
    Demand asked;
    char text[24];
    if (!read_record(RAM_DME_WANT, text, sizeof text)) return asked;
    char* rest = 0;
    const long long written = strtoll(text, &rest, 10);
    if (written <= 0 || written > now || now - written >= recent_ms) return asked;
    const int want = atoi(rest);
    asked.wanted = true;
    asked.load = (want & want_load) != 0;
    asked.track = (want & want_track) != 0;
    asked.rest = (want & want_rest) != 0;
    return asked;
}

// whether the page of another app is shown and needs the tunnel
inline bool others_ask(long long now) {
    enum { recent_ms = 3000 };
    static const char* const files[] = {RAM_OTHER_WANTS, 0};
    char text[24];
    for (const char* const* file = files; *file; ++file) {
        text[0] = 0;
        read_record(*file, text, sizeof text);
        const long long written = strtoll(text, 0, 10);
        if (written > 0 && now - written < recent_ms) return true;
    }
    return false;
}

inline bool publish(const Record& record) {
    char text[record_bytes];
    const int size = record.format(text, sizeof text);
    return size > 0 && ::publish(RAM_DME_VALUES, RAM_DME_VALUES ".new", text, size);
}
}
#endif
