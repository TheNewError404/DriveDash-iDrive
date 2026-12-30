// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// keeps the drives: a row every half second while the engine runs, in files that take turns, the oldest makes room
#ifndef APPS_MY_DASHBOARD_READER_DRIVES_HPP
#define APPS_MY_DASHBOARD_READER_DRIVES_HPP
#include "apps/my-dashboard/drive_files.h"
#include "apps/my-dashboard/reader/engines.hpp"
#include "apps/my-dashboard/reader/feed.hpp"
#include <sys/statvfs.h>

namespace dme {
class Drives {
public:
    Drives() : engine_(), slot_(-1), start_ms_(0), row_ms_(0), wrote_ms_(0), used_(0), name_(0), resting_(false) {}

    // its name can come a moment after the drive began; an engine that is not known shows its number
    void engine(const Engine& engine, unsigned index) {
        if (engine.kind == unknown) snprintf(engine_, sizeof engine_, "%06X", index & 0xFFFFFF);
        else if (index) snprintf(engine_, sizeof engine_, "%s", engine.name);
        if (name_) write_name();
    }
    void tick(long long now, const Record& dme) {
        if (now - row_ms_ < row_every_ms) return;
        row_ms_ = now;
        char car[160];
        if (!access(DRIVES_OFF, F_OK) || !car_line(now, car) || atoi(car + 1) < turning_rpm) return flush(now);
        // a stop of ten minutes ends a drive, and so does a full file
        if (slot_ < 0 || now - wrote_ms_ > pause_ms || size() > drive_bytes) begin(now);
        if (slot_ < 0) return;
        row(now, car, dme);
        if (used_ > sizeof text_ - 2 * widest || now - wrote_ms_ >= batch_ms) flush(now);
    }

    // what is not on the disk yet
    void flush(long long now) {
        if (!used_ || slot_ < 0) return;
        char path[96];
        const int fd = open(file(slot_, path), O_WRONLY | O_CREAT | O_APPEND, 0644);
        const bool written = fd >= 0 && write_whole(fd, text_, used_);
        if (fd >= 0) close(fd);
        if (!written) fprintf(stderr, "nbt_dash drive not kept, errno=%d\n", errno);
        used_ = 0;
        name_ = 0;
        wrote_ms_ = now;
        remember();
    }

private:
    enum { row_every_ms = 500, batch_ms = 10000, pause_ms = 600000, turning_rpm = 400, widest = 256,
           name_width = 12 };

    static const char* file(int slot, char (&path)[96]) {
        snprintf(path, sizeof path, DRIVE_FILE, slot);
        return path;
    }

    long long size() const {
        char path[96];
        struct stat about;
        return stat(file(slot_, path), &about) ? 0 : (long long)about.st_size;
    }

    // a reader that starts again goes on with the drive of the one before it
    void begin(long long now) {
        char text[64];
        if (slot_ < 0 && read_record(RAM_DRIVE, text, sizeof text)) {
            char* rest = 0;
            const long slot = strtol(text, &rest, 10);
            start_ms_ = strtoll(rest, &rest, 10);
            wrote_ms_ = strtoll(rest, 0, 10);
            slot_ = slot >= 0 && slot < drive_slots ? int(slot) : -1;
            if (slot_ >= 0 && now >= wrote_ms_ && now - wrote_ms_ <= pause_ms && size() <= drive_bytes) return;
        }
        flush(now);
        struct statvfs disk;
        if (statvfs(DASH_HOME, &disk) || disk.f_bavail * (double)disk.f_frsize < drive_room) {
            if (!resting_) fprintf(stderr, "nbt_dash keeps no drives, the disk is full\n");
            resting_ = true;
            slot_ = -1;
            return;
        }
        slot_ = oldest();
        start_ms_ = wrote_ms_ = now;
        char path[96], date[32] = "-";
        unlink(file(slot_, path));
        const time_t wall = time(0);
        struct tm at;
        if (localtime_r(&wall, &at) && at.tm_year > 120) strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", &at);
        used_ = snprintf(text_, sizeof text_, "DriveDash drive 1,%s,", date);
        name_ = text_ + used_;
        memset(name_, ' ', name_width);
        used_ += name_width;
        used_ += snprintf(text_ + used_, sizeof text_ - used_, "\n" DRIVE_COLUMNS "\n");
        write_name();
    }

    // its place in the first line has a fixed width, with spaces after a short name
    void write_name() { memcpy(name_, engine_, strlen(engine_)); }

    static int oldest() {
        int found = 0;
        time_t least = 0;
        for (int i = 0; i < drive_slots; ++i) {
            char path[96];
            struct stat about;
            if (stat(file(i, path), &about)) return i;
            if (!i || about.st_mtime < least) {
                found = i;
                least = about.st_mtime;
            }
        }
        return found;
    }

    void remember() const {
        char line[64];
        const int size = snprintf(line, sizeof line, "%d %lld %lld\n", slot_, start_ms_, wrote_ms_);
        ::publish(RAM_DRIVE, RAM_DRIVE ".tmp", line, size);
    }

    // the values of the DME in its own units, as in the record
    void row(long long now, const char* car, const Record& dme) {
        used_ += snprintf(text_ + used_, sizeof text_ - used_, "%lld%s", (now - start_ms_) / 100, car);
        for (int i = 0; i < behind; ++i) {
            const bool there = recent(now, dme.ms[i], window_ms(i));
            used_ += there ? snprintf(text_ + used_, sizeof text_ - used_, ",%d", dme.value[i])
                           : snprintf(text_ + used_, sizeof text_ - used_, ",");
        }
        text_[used_++] = '\n';
    }

    char engine_[name_width + 1];
    int slot_;            // -1 while no file is chosen
    long long start_ms_, row_ms_, wrote_ms_;
    char text_[8192];     // the rows since the last write
    unsigned used_;
    char* name_;          // the place of the engine in the first line, while that is not written yet
    bool resting_;        // the disk was full
};
}
#endif