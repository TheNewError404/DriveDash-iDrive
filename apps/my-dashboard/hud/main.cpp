// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the head-up display: engine speed bar and gear with the engine, turns of Maps while Android Auto guides
// "nbt_hud_solo DIARY" stands guard and does the work in another process: when that one crashes it clears the display
#include "diary.hpp"
#include "work.hpp"
#include <errno.h>
#include <fcntl.h>
#include <process.h>
#include <spawn.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {
using namespace hud;

void on_signal(int) { hud::stop = 1; }

pid_t launch(char* program, const char* what, char* diary) {
    char word[16];
    snprintf(word, sizeof word, "%s", what);
    char* arguments[] = {program, word, diary, NULL};
    return spawnv(P_NOWAIT, program, arguments);
}

// started by the dashboard, it ends when the driver turns it off there
bool with_car = false;
bool ending() {
    if (with_car && (access(enabled, F_OK) || !access(unwanted, F_OK))) hud::stop = 1;
    return hud::stop;
}

// one at a time; when the car starts /fs/ram3 may come after this program, and one turned off takes a while to end
bool only_one() {
    for (int i = 0; i < 120 && !ending(); ++i) {
        const int fd = open("/fs/ram3/my-dashboard-hud.lock", O_RDWR | O_CREAT, 0600);
        if (fd >= 0) {
            struct flock whole;
            memset(&whole, 0, sizeof whole);
            whole.l_type = F_WRLCK;
            whole.l_whence = SEEK_SET;
            // stays open until the program ends
            if (!fcntl(fd, F_SETLK, &whole)) return true;
            close(fd);
            if (!with_car || i >= 30) return false;
        }
        sleep(1);
    }
    return false;
}

void pause_for(int seconds) {
    for (int i = 0; i < seconds * 5 && !ending(); ++i) usleep(200000);
}

// one shift of work, cleaned up after a bad end; returns how it ended
int shift(char* program, char* diary) {
    const pid_t child = launch(program, "work", diary);
    if (child < 0) return closed;
    int outcome = 0;
    for (bool told = false;;) {
        const pid_t who = waitpid(child, &outcome, WNOHANG);
        if (who == child || (who < 0 && errno != EINTR)) break;
        if (ending() && !told) told = !kill(child, SIGTERM);
        usleep(200000);
    }
    // ended well, or before anything was on, or the director has cleaned up
    const int how = WIFEXITED(outcome) ? WEXITSTATUS(outcome) : int(stuck);
    if (how < stuck || how == failed) return how;
    const pid_t cleaner = launch(program, "clean", diary);
    if (cleaner > 0) waitpid(cleaner, &outcome, 0);
    set_mark(false);
    return how;
}

// with the car it waits for iDrive, and a fault ends the automatic start
int guard(char* program, char* diary) {
    if (!only_one()) return 1;
    if (!access(mark, F_OK)) {
        // the last time iDrive went off or restarted with the bar on and the engine running
        unlink(enabled);
        set_mark(false);
        if (with_car) add_note(diary, "iDrive had restarted with the bar on: no more start with the car");
        if (with_car) return 0;
    }
    if (with_car && now() < 120000) pause_for(20);
    for (int tries = 0; !ending(); ++tries) {
        const int how = shift(program, diary);
        if (how == failed || how == stuck) {
            unlink(enabled);
            return 0;
        }
        // a MOST that is late at the start or goes off with the car is no fault
        if (how == closed || (how == no_network && !with_car)) return 0;
        pause_for(tries < 10 ? 15 : 120);
    }
    return 0;
}
}

int main(int argc, char** argv) {
    static char at_home[] = HUD_HOME "hud-solo.txt";
    if (argc < 1 || argc > 3) return 2;
    signal(SIGPIPE, SIG_IGN);
    signal(SIGHUP, SIG_IGN);
    signal(SIGTERM, on_signal);
    signal(SIGINT, on_signal);
    with_car = argc == 1;
    if (argc < 3) return guard(argv[0], argc == 2 ? argv[1] : at_home);
    // the MOST library keeps its callbacks until the program ends
    _exit(!strcmp(argv[1], "work") ? work(argv[2]) : !strcmp(argv[1], "clean") ? clean(argv[2]) : 2);
}
