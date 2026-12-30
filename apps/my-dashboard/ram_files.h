// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// volatile records for the DriveDash page and its reader
#ifndef APPS_MY_DASHBOARD_RAM_FILES_H
#define APPS_MY_DASHBOARD_RAM_FILES_H
// every app that reads the diagnostic tunnel names this lock, so one reader asks at a time
#define RAM_TUNNEL_LOCK "/fs/ram3/boost-and-torque-reader.lock"
#define RAM_PAGE_LOG "/fs/ram3/my-dashboard-page.log"
// for the lines from before /fs/ram3 is mounted
#define RAM_EARLY_LOG "/dev/shmem/my-dashboard-page.log"
#define RAM_READER_LOG "/fs/ram3/my-dashboard-reader.log"
// iDrive can load the page before /fs/ram3 is mounted, so the mark of this start lies in procnto's own memory
#define RAM_LOADED "/dev/shmem/my-dashboard-loaded"
// the DME values the page shows beyond CDS, and the demand that keeps their reader going
#define RAM_DME_WANT "/fs/ram3/my-dashboard-dme-want"
#define RAM_DME_VALUES "/fs/ram3/my-dashboard-dme"
#define RAM_DME_INSTANCE_LOCK "/fs/ram3/my-dashboard-dme.lock"
// where the pages of the other apps write their clock while they need the tunnel
#define RAM_OTHER_WANTS "/fs/ram3/boost-and-torque-want", "/fs/ram3/boost-sport-want", "/fs/ram3/g-force-want", \
                        "/fs/ram3/trip-and-fuel-want", "/fs/ram3/acceleration-timer-want"
// a strange moment on its way from the page to the event register
#define RAM_DME_EVENT "/fs/ram3/my-dashboard-event"
// what the car does, for a program that draws in the head-up display or keeps the drive: page/share.hpp writes it, and
// it stays when the page stops, so a line older than a second and a half is no reading
#define RAM_HUD_FEED "/fs/ram3/my-dashboard-hud"
#endif
