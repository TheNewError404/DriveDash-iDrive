// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the work of the head-up display program, done in a process of its own, and the files it shares with its guard
#ifndef APPS_MY_DASHBOARD_HUD_WORK_HPP
#define APPS_MY_DASHBOARD_HUD_WORK_HPP
#include <signal.h>

#define HUD_HOME "/var/opt/hmi/data/rw/Plugins/MyDashboard/"

namespace hud {
const char* const enabled = HUD_HOME "hud-solo-on";  // there: it starts with the car
const char* const unwanted = HUD_HOME "hud-off";     // there: the driver has turned it off
const char* const mark = HUD_HOME "hud-solo-mark";   // there while the bar is on with the engine running

// how the work ends
enum { closed = 0, no_diary = 1, no_network = 3, no_thread = 4, stuck = 5, lost_link = 6, failed = 7 };

extern volatile sig_atomic_t stop;  // a signal asked to end

void set_mark(bool there);
int work(const char* diary);
// turns off all that the work may have turned on, over a new link
int clean(const char* diary);
}
#endif
