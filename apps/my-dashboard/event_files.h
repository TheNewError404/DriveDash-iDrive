// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the app's folder on the head unit, nbt_dash's event register in it, the driver's choice and Chrono's runs
#ifndef APPS_MY_DASHBOARD_EVENT_FILES_H
#define APPS_MY_DASHBOARD_EVENT_FILES_H
#ifndef DASH_HOME
#define DASH_HOME "/var/opt/hmi/data/rw/Plugins/MyDashboard"
#endif
// a full register becomes the old one, so the two never take more than twice register_bytes
#define EVENT_REGISTER DASH_HOME "/events.txt"
#define EVENT_REGISTER_OLD DASH_HOME "/events-old.txt"
// there while the driver wants no reading in the background, while its first minutes run, and once they went well
#define BACKGROUND_OFF DASH_HOME "/background-off"
#define BACKGROUND_TRIAL DASH_HOME "/background-trial"
#define BACKGROUND_PROVEN DASH_HOME "/background-proven"
// there while the driver wants no drives recorded
#define DRIVES_OFF DASH_HOME "/drives-off"
// there while the driver wants the track mode, which is off from the start
#define TRACK_ON DASH_HOME "/track-on"
// Chrono's runs, each set of intervals in a file of its own; and there while its first pictures are drawn, once that
// went well, after it was cut short, and when it is off for this library
#ifdef DASH_US
#define CHRONO_RUNS DASH_HOME "/chrono-us.txt"
#else
#define CHRONO_RUNS DASH_HOME "/chrono.txt"
#endif
#define CHRONO_TRIAL DASH_HOME "/chrono-trial"
#define CHRONO_PROVEN DASH_HOME "/chrono-proven"
#define CHRONO_AGAIN DASH_HOME "/chrono-again"
#define CHRONO_OFF DASH_HOME "/chrono-off"
// the program that draws in the head-up display by itself, there while it may start with the car, and there while the
// driver does not want it
#define HUD_PROGRAM DASH_HOME "/nbt_hud_solo"
#define HUD_ON DASH_HOME "/hud-solo-on"
#define HUD_OFF DASH_HOME "/hud-off"
// the longest text the page hands over at once
enum { event_bytes = 6144, register_bytes = 256 * 1024 };
#endif
