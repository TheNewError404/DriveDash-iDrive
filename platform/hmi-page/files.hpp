// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the page's small files: marks that outlive a restart, and its log
#ifndef PLATFORM_HMI_PAGE_FILES_HPP
#define PLATFORM_HMI_PAGE_FILES_HPP
#include <stdint.h>
#include <time.h>

namespace hmi {
// all full paths, given by the app; early_log is for the time before the memory disk of log is there
struct Files {
    const char *armed, *attempt, *disabled, *proven, *displayed;
    const char *loaded, *library, *log, *early_log, *program_log;
    const char* off_switch[2];
};
extern const Files files;

inline uint64_t now_ms() {
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return uint64_t(t.tv_sec) * 1000 + uint64_t(t.tv_nsec) / 1000000;
}

bool there(const char* path);
// a mark is a file that exists; both return whether that is certain, also after a power cut
bool put_mark(const char* path);
bool drop_mark(const char* path);
void settle_folder(const char* path_in_it);

// one line with the seconds since the head unit's start
void note(const char* text);
}
#endif
