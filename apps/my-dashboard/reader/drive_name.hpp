// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// writes the engine into the first line of a drive, where a place of fixed width waits for it
#ifndef APPS_MY_DASHBOARD_READER_DRIVE_NAME_HPP
#define APPS_MY_DASHBOARD_READER_DRIVE_NAME_HPP
#include "platform/exchange/exchange.hpp"
#include <string.h>

namespace dme {
enum { name_width = 12 };

// false while there is no name yet: behind another app's page the engine is known long after the drive began
inline bool name_drive(const char* path, const char* engine) {
    const int fd = *engine ? open(path, O_RDWR) : -1;
    if (fd < 0) return false;
    char head[64], text[name_width + 1];
    const ssize_t size = read(fd, head, sizeof head - 1);
    head[size > 0 ? size : 0] = 0;
    const char* place = strchr(head, ',');
    if (place) place = strchr(place + 1, ',');
    snprintf(text, sizeof text, "%-12s", engine);
    const bool named = place && place + 1 + name_width <= head + size &&
                       lseek(fd, place + 1 - head, SEEK_SET) >= 0 && write_whole(fd, text, name_width);
    close(fd);
    return named;
}
}
#endif
