// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the drives that nbt_dash keeps in the app's folder, for the installer to show and to save
#ifndef APPS_MY_DASHBOARD_DRIVE_FILES_H
#define APPS_MY_DASHBOARD_DRIVE_FILES_H
#include "apps/my-dashboard/event_files.h"
#define DRIVE_FILE DASH_HOME "/drive-%d.csv"
// the file in use, when it began and when it was last written, for the next reader until the head unit restarts
#define RAM_DRIVE "/fs/ram3/my-dashboard-drive"
// tenths of a second, then page/share.hpp's line, then the record of the DME; installer/drives.js knows the units
#define DRIVE_COLUMNS "time,rpm,gear,speed,pedal,brake,g_side,g_along,torque,coolant,oil," \
                      "boost,boost_target,oil_pressure,intake,gearbox,ambient,exhaust,rail,lambda,lambda_target,fuel," \
                      "rail_target,wastegate,battery,advance,knock,slope," \
                      "retard_1,retard_2,retard_3,retard_4,retard_5,retard_6"
// a file takes about two and a half hours; the disk keeps at least drive_room free
enum { drive_slots = 8, drive_bytes = 2 * 1024 * 1024, drive_room = 64 * 1024 * 1024 };
#endif