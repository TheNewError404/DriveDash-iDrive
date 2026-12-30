// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the queue of lines, and the file they end up in
#include "diary.hpp"
#include "platform/exchange/held.hpp"
#include <deque>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

namespace hud {
namespace {
pthread_mutex_t lines_lock = PTHREAD_MUTEX_INITIALIZER;
std::deque<std::string> lines;
unsigned lost = 0;
int output = -1;
enum { max_lines = 1000, max_waiting = 200000, max_file = 300000 };
}

uint64_t now() {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) return 0;
    return t.tv_nsec / 1000000 + 1000ULL * t.tv_sec;
}

bool open_diary(const char* name) {
    struct stat s;
    const bool large = !stat(name, &s) && s.st_size > max_file;
    output = open(name, O_WRONLY | O_CREAT | O_APPEND | (large ? O_TRUNC : 0), 0644);
    const int nowhere = open("/dev/null", O_RDWR);
    if (output < 0 || nowhere < 0) return false;
    for (int fd = 0; fd < 3; ++fd)
        if (fd != output) dup2(nowhere, fd);
    return true;
}

void say(const char* format, ...) {
    char text[900];
    const int start = snprintf(text, sizeof text, "%llu ", (unsigned long long)now());
    va_list args;
    va_start(args, format);
    vsnprintf(text + start, sizeof text - start, format, args);
    va_end(args);
    const Held k(lines_lock);
    if (lines.size() < max_lines) lines.push_back(text);
    else ++lost;
}

void flush() {
    static std::string text;
    if (text.size() > max_waiting) text.clear();
    {
        const Held k(lines_lock);
        for (; !lines.empty(); lines.pop_front()) text += lines.front() + "\n";
        if (lost) {
            char note[40];
            snprintf(note, sizeof note, "0 lost %u\n", lost);
            text += note;
            lost = 0;
        }
    }
    while (!text.empty()) {
        const ssize_t did = write(output, text.data(), text.size());
        if (did <= 0) return;
        text.erase(0, did);
    }
}

void save() {
    flush();
    fsync(output);
}

void add_note(const char* name, const char* text) {
    const int fd = open(name, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0) return;
    char line[200];
    const unsigned at = unsigned(now());
    const int n = snprintf(line, sizeof line, "%u start %ld\n%u end: %s\n", at, long(time(NULL)), at, text);
    if (n < int(sizeof line) && write(fd, line, n) == n) fsync(fd);
    close(fd);
}
}
