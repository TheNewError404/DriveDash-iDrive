// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// starting the program apart from iDrive: in a group of its own, with its own output and nothing inherited
#include "platform/hmi-page/helper.hpp"
#include "platform/hmi-page/files.hpp"
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <string.h>
#include <unistd.h>

namespace hmi {
namespace {
// without iDrive's own settings, which load its graphics into every program
char libraries[] = "LD_LIBRARY_PATH=/opt/sys/lib:/lib:/usr/lib:/boot/lib";
char programs[] = "PATH=/bin:/usr/bin:/boot/bin";
char* surroundings[] = {libraries, programs, 0};

pid_t run(const char* path, int output) {
    struct inheritance how;
    memset(&how, 0, sizeof how);
    how.flags = SPAWN_NOZOMBIE | SPAWN_SETGROUP | SPAWN_SETSIGMASK | SPAWN_SETSIGDEF;
    how.pgroup = SPAWN_NEWPGROUP;
    sigemptyset(&how.sigmask);
    sigfillset(&how.sigdefault);
    char* arguments[] = {const_cast<char*>(path), 0};
    const int channels[3] = {SPAWN_FDCLOSED, output, output};
    return spawn(path, 3, channels, &how, arguments, surroundings);
}

}

pid_t launch(const char* path, const char* output) {
    enum { longest_log = 256 * 1024 };
    const int log = open(output, O_WRONLY | O_CREAT | O_APPEND, 0600);
    if (log < 0) return -1;
    if (lseek(log, 0, SEEK_END) > longest_log) ftruncate(log, 0);
    const pid_t pid = run(path, log);
    close(log);
    return pid;
}

bool alive(pid_t pid) { return pid > 1 && kill(pid, 0) == 0; }

bool Helper::running() const { return alive(last_) || alive(earlier_); }

void Helper::start(uint64_t now) {
    started_ = now;
    if (alive(last_)) earlier_ = last_;
    last_ = launch(path_, files.program_log);
    if (last_ < 1) note("the program does not start");
}
}
