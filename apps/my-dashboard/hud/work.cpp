// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// brings together the link, the phone and the director, and clears the display when asked to
#include "work.hpp"
#include "diary.hpp"
#include "director.hpp"
#include "network.hpp"
#include "phone.hpp"
#include <fcntl.h>
#include <pthread.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

namespace hud {
volatile sig_atomic_t stop = 0;

namespace {
// the work can hang in a send that never returns: it ends then, and the guard clears the display
volatile uint64_t heartbeat = 0;
void* watch(void*) {
    for (;;) {
        sleep(1);
        if (heartbeat && now() > heartbeat + 10000) {
            say("stuck for ten seconds, ending");
            flush();
            _exit(stuck);
        }
    }
    return NULL;
}

void run(Director& director, Network& network) {
    static Phone phone;
    bool marked = false, night = false;
    while (!director.finished()) {
        std::deque<Message> arrived;
        network.collect(arrived);
        for (; !arrived.empty(); arrived.pop_front()) director.hears(arrived.front());
        if (stop) director.stop();
        Car car = network.car_now();
        heartbeat = now();
        if (car.night != night) say((night = car.night) ? "night: orange bar" : "day: white bar");
        car.step = phone.step(heartbeat);
        network.ask_night(heartbeat);
        const unsigned wait = director.tick(heartbeat, car);
        if (director.at_risk() != marked) set_mark(marked = !marked);
        if (network.written()) save();
        // never more than a second, or the watch takes it for a hang
        if (wait) usleep((wait < 1000 ? wait : 1000) * 1000);
    }
}
}

void set_mark(bool there) {
    if (!there) {
        unlink(mark);
        return;
    }
    const int fd = open(mark, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return;
    fsync(fd);
    close(fd);
}

int work(const char* diary) {
    static Network network;
    if (!open_diary(diary)) return no_diary;
    say("start %ld", long(time(NULL)));
    if (!network.start("DRIVEDASH_HUD")) {
        say("end: the MOST does not answer");
        save();
        return no_network;
    }
    say("linked as %04X", network.address());
    save();
    static Director director(network, network.address());
    pthread_t thread;
    heartbeat = now();
    if (pthread_create(&thread, NULL, watch, NULL)) return no_thread;
    run(director, network);
    say("end: %s, %d drawings, %d ms on average, slowest %d", director.reason(), director.pictures,
        director.pictures ? director.total_ms / director.pictures : 0, director.longest_ms);
    save();
    set_mark(false);
    if (strstr(director.reason(), "lost")) return lost_link;
    return strstr(director.reason(), "the cluster") ? failed : closed;
}

int clean(const char* diary) {
    static Network network;
    if (!open_diary(diary)) return no_diary;
    alarm(20);
    const bool up = network.start("DRIVEDASH_CLEAN");
    for (int round = 0; up && round < 2; ++round) {
        static const Order orders[] = {{drawing, 6, 0, show, 3, {0, panel, 0}},
                                       {drawing, 6, 0, show, 3, {0, zone, 0}},
                                       {drawing, 6, 0, clear, 2, {0, zone}},
                                       {drawing, 6, 0, show, 3, {0, container, 0}},
                                       {guidance, status, 0, open_guidance, 1, {0}}};
        for (unsigned i = 0; i < sizeof orders / sizeof *orders; ++i) {
            network.send(orders[i]);
            usleep(30000);
        }
        usleep(500000);
    }
    say(up ? "cleared by the guard" : "the guard cannot clear: the MOST does not answer");
    save();
    return 0;
}
}
