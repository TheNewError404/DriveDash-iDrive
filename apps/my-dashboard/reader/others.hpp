// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// whether another app needs the tunnel, so that the reader leaves it while the dashboard is in the background
#ifndef APPS_MY_DASHBOARD_READER_OTHERS_HPP
#define APPS_MY_DASHBOARD_READER_OTHERS_HPP
#include "apps/my-dashboard/ram_files.h"
#include "platform/exchange/exchange.hpp"
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

namespace dme {
// a page that needs values writes its clock to its own file again and again
inline bool asks(const char* path, long long now) {
    enum { recent_ms = 3000 };
    char text[24] = "";
    read_record(path, text, sizeof text);
    const long long written = strtoll(text, 0, 10);
    return written > 0 && now - written < recent_ms && written - now < recent_ms;
}

// these files are called after their app, with the same ending for all; the dashboard has one as well
inline bool of_another_app(const char* name) {
    static const char own[] = "my-dashboard", ending[] = "-want";
    const size_t size = strlen(name), tail = sizeof ending - 1;
    return size > tail && !strcmp(name + size - tail, ending) && strncmp(name, own, sizeof own - 1);
}

// a fault reader has no clock there, but its progress file is new while it waits or reads; the driver then looks at the
// list for a while before a fault is cleared, and that does not wait for the tunnel: the file goes away just before
inline bool reads_faults(long long now) {
    enum { recent_s = 120, gone_ms = 10000 };
    static long long seen_ms = 0;
    struct stat about;
    if (stat(RAM_OTHER_FAULTS, &about)) return seen_ms && now - seen_ms < gone_ms;
    const long long age = (long long)time(0) - about.st_mtime;
    seen_ms = age < recent_s && age > -recent_s ? now : 0;
    return seen_ms;
}

// whether the page of another app is shown and needs the tunnel
inline bool others_ask(long long now) {
    if (reads_faults(now)) return true;
    DIR* const folder = opendir(RAM_FOLDER);
    if (!folder) return false;
    bool found = false;
    while (const dirent* entry = found ? 0 : readdir(folder)) {
        char path[128];
        if (!of_another_app(entry->d_name)) continue;
        const int size = snprintf(path, sizeof path, RAM_FOLDER "/%s", entry->d_name);
        found = size > 0 && size < int(sizeof path) && asks(path, now);
    }
    closedir(folder);
    return found;
}
}
#endif
