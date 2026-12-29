// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// moves the page's event texts from RAM to the disk, so iDrive never waits for it, and adds the reader's own lines
#ifndef APPS_MY_DASHBOARD_READER_JOURNAL_HPP
#define APPS_MY_DASHBOARD_READER_JOURNAL_HPP
#include "apps/my-dashboard/event_files.h"
#include "apps/my-dashboard/ram_files.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

namespace dme {
class Journal {
public:
    Journal() : looked_ms_(0) {}

    void poll(long long now) {
        if (now - looked_ms_ < look_ms) return;
        looked_ms_ = now;
        store();
    }

    // the page writes the next text once this one is gone
    void store() {
        const int fd = open(RAM_DME_EVENT, O_RDONLY | O_NONBLOCK);
        if (fd < 0) return;
        const ssize_t size = read(fd, text_, sizeof text_);
        close(fd);
        if (size > 0 && !append(text_, size)) fprintf(stderr, "nbt_dash event not kept, errno=%d\n", errno);
        unlink(RAM_DME_EVENT);
    }

    // one line with the date, between the page's entries
    void note(const char* text) const {
        const time_t wall = time(0);
        struct tm now;
        char date[32] = "-", line[160];
        if (localtime_r(&wall, &now) && now.tm_year > 120) strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", &now);
        const int size = snprintf(line, sizeof line, "\n%s  %s\n", date, text);
        if (size > 0 && size < int(sizeof line)) append(line, size);
    }

private:
    enum { look_ms = 500 };

    bool append(const char* text, ssize_t size) const {
        struct stat s;
        if (stat(EVENT_REGISTER, &s) == 0 && s.st_size + size > register_bytes)
            rename(EVENT_REGISTER, EVENT_REGISTER_OLD);
        const int fd = open(EVENT_REGISTER, O_WRONLY | O_CREAT | O_APPEND, 0644);
        if (fd < 0) return false;
        const bool written = write(fd, text, size) == size;
        return close(fd) == 0 && written;
    }

    long long looked_ms_;
    char text_[event_bytes];
};
}
#endif
