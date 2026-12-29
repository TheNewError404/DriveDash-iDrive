// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the car's own data that the dashboard asks iDrive for, and how often
#ifndef APPS_MY_DASHBOARD_PAGE_FEEDS_HPP
#define APPS_MY_DASHBOARD_PAGE_FEEDS_HPP
#include "platform/hmi-page/screen.hpp"

namespace dash {
enum { feed_rpm, feed_speed, feed_torque, feed_temperature, feed_acceleration, feed_pedal, feed_brake, feed_gear,
       feed_probe, feeds_end = feed_probe + 4 };

const hmi::Feed feeds[feeds_end] = {
    {"engine.RPMSpeed", 100, 1000, false}, {"driving.speedActual", 100, 1000, false},
    {"engine.torque", 100, 1000, false}, {"engine.temperature", 1000, 2500, false},
    {"driving.acceleration", 100, 500, true}, {"driving.acceleratorPedal", 100, 500, true},
    {"driving.brakeContact", 100, 500, true}, {"driving.gear", 200, 1000, true},
    // only for the log, see probe.hpp
    {"driving.DSCActive", 500, 5000, false}, {"driving.mode", 500, 5000, false},
    {"driving.FDRControl", 500, 5000, false}, {"sensors.temperatureInterior", 2000, 30000, false}};
}
#endif
