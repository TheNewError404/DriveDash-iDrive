// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the runs in a file of the app's folder, which updates keep
#ifndef APPS_MY_DASHBOARD_CHRONO_STORE_HPP
#define APPS_MY_DASHBOARD_CHRONO_STORE_HPP
#include "apps/my-dashboard/chrono/book.hpp"
#include "apps/my-dashboard/event_files.h"
#include "platform/exchange/exchange.hpp"
#include "platform/hmi-page/files.hpp"

namespace chrono {
// text is room for the file; a power cut leaves either the old file or the new one
inline bool save_book(const Book& book, char* text) {
    const unsigned size = book.write(text);
    if (!publish(CHRONO_RUNS, CHRONO_RUNS ".tmp", text, size, true)) return false;
    hmi::settle_folder(CHRONO_RUNS);
    return true;
}

// false when there is a file that cannot be used
inline bool load_book(Book& book, char* text) {
    const int fd = open(CHRONO_RUNS, O_RDONLY);
    if (fd < 0) return errno == ENOENT;
    const ssize_t size = read(fd, text, Book::text_bytes - 1);
    close(fd);
    if (size <= 0) return false;
    text[size] = 0;
    return book.read(text);
}
}
#endif
