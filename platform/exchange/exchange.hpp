// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// small files in memory through which the page and its reader talk, each one replaced as a whole
#ifndef PLATFORM_EXCHANGE_EXCHANGE_HPP
#define PLATFORM_EXCHANGE_EXCHANGE_HPP
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

// a stamp of 0 stands for never, and one from the future is not believed
inline bool recent(uint64_t now, uint64_t stamp, unsigned window_ms) {
    if (stamp == 0 || stamp > now) return false;
    return now - stamp < window_ms;
}

inline bool write_whole(int fd, const char* data, size_t left) {
    while (left) {
        const ssize_t done = write(fd, data, left);
        if (done < 0 && errno == EINTR) continue;
        if (done <= 0) return false;
        data += done;
        left -= size_t(done);
    }
    return true;
}

// the other side sees the old text or the new one, never a part: it is written aside and then takes the name
// lasting is for the disk: after a power cut there is one of the two as well
inline bool publish(const char* path, const char* aside, const void* data, size_t size, bool lasting = false) {
    if (unlink(aside) != 0 && errno != ENOENT) return false;
    const int fd = open(aside, O_WRONLY | O_CREAT | O_EXCL, S_IRUSR | S_IWUSR);
    if (fd == -1) return false;
    const bool written = write_whole(fd, static_cast<const char*>(data), size) && (!lasting || fsync(fd) == 0);
    const bool closed = close(fd) == 0;
    if (written && closed && rename(aside, path) == 0) return true;
    unlink(aside);
    return false;
}

// a descriptor for reading, or -1 for anything but a plain file of the same user
inline int open_record(const char* path) {
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd == -1) return -1;
    struct stat about;
    const bool ours = fstat(fd, &about) == 0 && S_ISREG(about.st_mode) && about.st_uid == geteuid();
    if (ours) return fd;
    close(fd);
    return -1;
}

// the text of such a file, and whether it is a whole one: all of them end with a line feed
inline bool read_record(const char* path, char* text, size_t room) {
    const int fd = open_record(path);
    if (fd == -1) return false;
    const ssize_t got = read(fd, text, room - 1);
    close(fd);
    const size_t size = got > 0 ? size_t(got) : 0;
    text[size] = 0;
    return size > 1 && text[size - 1] == '\n';
}

#endif
