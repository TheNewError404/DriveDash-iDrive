// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// writing marks so that they survive the ignition being turned off right after, and the log
#include "platform/hmi-page/files.hpp"
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace hmi {
namespace {
pthread_mutex_t one_line = PTHREAD_MUTEX_INITIALIZER;

bool flushed(int fd) {
    const bool ok = fsync(fd) == 0;
    return close(fd) == 0 && ok;
}

// the lines from before the memory disk was there go in front
void bring_early(int log) {
    const int fd = open(files.early_log, O_RDONLY);
    if (fd < 0) return;
    char text[1024];
    for (ssize_t size; (size = read(fd, text, sizeof text)) > 0;) write(log, text, size);
    close(fd);
    unlink(files.early_log);
}

int open_log() {
    enum { longest = 256 * 1024 };
    const int how = O_WRONLY | O_CREAT | O_APPEND;
    const int fd = open(files.log, how, 0644);
    if (fd < 0) return open(files.early_log, how, 0644);
    if (lseek(fd, 0, SEEK_END) > longest) ftruncate(fd, 0);
    bring_early(fd);
    return fd;
}
}

bool there(const char* path) { return access(path, F_OK) == 0; }

void settle_folder(const char* path) {
    char folder[128];
    const char* const end = strrchr(path, '/');
    if (!end || end - path >= int(sizeof folder)) return;
    memcpy(folder, path, end - path);
    folder[end - path] = 0;
    const int fd = open(folder, O_RDONLY);
    if (fd >= 0) flushed(fd);
}

bool put_mark(const char* path) {
    const int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool ok = write(fd, "1\n", 2) == 2;
    if (!flushed(fd) || !ok) return false;
    settle_folder(path);
    return true;
}

bool drop_mark(const char* path) {
    if (unlink(path) != 0) return errno == ENOENT;
    settle_folder(path);
    return true;
}

void note(const char* text) {
    char line[200];
    const uint64_t now = now_ms();
    int size = snprintf(line, sizeof line - 1, "%u.%03u %s", unsigned(now / 1000), unsigned(now % 1000), text);
    if (size < 0) return;
    if (size > int(sizeof line) - 2) size = sizeof line - 2;
    line[size++] = '\n';
    pthread_mutex_lock(&one_line);
    const int fd = open_log();
    if (fd >= 0) {
        write(fd, line, size);
        close(fd);
    }
    pthread_mutex_unlock(&one_line);
}
}
