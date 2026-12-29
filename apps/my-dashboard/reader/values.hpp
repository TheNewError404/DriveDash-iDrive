// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the DME values of the dashboard: their identifiers, and what their raw numbers mean
#ifndef APPS_MY_DASHBOARD_READER_VALUES_HPP
#define APPS_MY_DASHBOARD_READER_VALUES_HPP
#include "apps/my-dashboard/dme_record.hpp"
#include <math.h>
#include <stdint.h>

namespace dme {
enum { knock_counters = 9, group_max = 3 };

// identifiers of the N55 DME (MEVD17.2) as answered by the car over the diagnostic cable
// the value is raw * times / over + plus, rounded, and is believed from low to high
struct Spec {
    unsigned did, bytes;
    double times, over, plus;
    int low, high;
};

inline const Spec& spec(Item item) {
    static const Spec all[asked_items] = {
        {0x4205, 2, 5, 64, 0, 200, 3500},          // boost pressure before the throttle, absolute
        {0x4AB0, 2, 5, 128, 0, 200, 3500},         // the boost the DME asks for, absolute
        {0x4436, 2, 1, 1, 0, 500, 11000},          // oil pressure, absolute
        {0x580F, 1, 3, 4, -48, -40, 140},          // intake air
        {0x4650, 1, 3, 4, -48, -40, 150},          // gearbox oil
        {0x4201, 2, 5, 128, 0, 500, 1100},         // ambient pressure
        {0x5896, 2, 3, 128, -273.15, -40, 1050},   // exhaust after the catalyst, from the DME's model
        {0x58EF, 2, 1, 200, 0, 0, 260},            // rail pressure
        {0x5889, 2, 1000, 4096, 0, 0, 16000},      // lambda before the catalyst; all ones while the sensor is off
        {0x5816, 2, 1000, 4096, 0, 0, 16000},      // the lambda the DME asks for at the sensor
        {0x5776, 1, 1, 1, 0, 0, 255},              // learned fuel quality: 0 is RON 98, 256 would be RON 91
        {0x5837, 2, 1, 200, 0, 0, 260},            // the rail pressure the DME asks for
        {0x5927, 1, 100, 256, 0, 0, 100},          // wastegate position; 93 at rest, so 0 is closed
        {0x5853, 2, 1, 1, 0, 6000, 18000},         // battery voltage from the sensor on its terminal
        {0x4A49, 2, 1, 1, 0, -600, 900},           // ignition angle put out, signed, of the first cylinder
        {0x4B10, 2, 1, 1, 0, 0, 65534},            // superknock counters, the first of them; all ones is no count
        {0x480D, 2, -1, 20, 64, -350, 350}};       // the road's slope in degrees: downhill comes as positive
    return all[item];
}

// two values have an identifier for each part: the ignition angle by cylinder, which the DME numbers by its firing
// order 1-5-3-6-2-4, and the superknock counters 0x4B10 to 0x4B15 and 0x4B20 to 0x4B22
inline unsigned did(Item item, unsigned part) {
    static const unsigned angles[cylinders] = {0x4A49, 0x4A4E, 0x4A4C, 0x4A4F, 0x4A4A, 0x4A4D};
    if (item == advance) return angles[part];
    if (item != knock) return spec(item).did;
    return part < 6 ? 0x4B10 + part : 0x4B20 + part - 6;
}

// halves go away from zero
inline int rounded(double value) { return value < 0 ? -int(0.5 - value) : int(value + 0.5); }

// in the units of Item; a slope no road has is given as out of range
inline int physical(Item item, unsigned raw) {
    const Spec& s = spec(item);
    const double value = (item == advance ? int16_t(raw) : double(raw)) * s.times / s.over + s.plus;
    if (item != slope) return rounded(value);
    return fabs(value) > 30 ? 9999 : rounded(1000 * tan(value * 3.14159265 / 180));
}
}
#endif
