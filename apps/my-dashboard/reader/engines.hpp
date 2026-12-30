// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// which engine a DME belongs to: the number that it gives for F150, and what follows from it
#ifndef APPS_MY_DASHBOARD_READER_ENGINES_HPP
#define APPS_MY_DASHBOARD_READER_ENGINES_HPP
#include "apps/my-dashboard/reader/values.hpp"

namespace dme {
struct Engine {
    unsigned index;
    const char* name;
    Kind kind;
    unsigned cylinders;  // whose ignition angles come in a known order, 0 where that is not clear
};

// the first one is the car DriveDash was made on; the others were never tried
inline const Engine* engines(unsigned& count) {
    static const Engine all[] = {
        {0x0F1910, "N55", petrol, 6}, {0x0F13F0, "N55", petrol, 6}, {0x0F1EA0, "S55", petrol, 6},
        {0x0F2220, "N55 Alpina", petrol, 6}, {0x0F1810, "N20", petrol, 4}, {0x0F17F0, "N13", petrol, 4},
        {0x0F1D20, "B38", petrol, 0}, {0x0F1D22, "B48", petrol, 0},
        {0x0F1A10, "S63TU", petrol, 0}, {0x0F1A20, "N63TU", petrol, 0},
        {0x0F1740, "N47", diesel, 0}, {0x0F18A0, "N47", diesel, 0}, {0x0F17B4, "N47", diesel, 0},
        {0x0F17B0, "N57", diesel, 0}, {0x0F17B8, "N57", diesel, 0}, {0x0F17BC, "N57", diesel, 0},
        {0x0F1920, "N57", diesel, 0}, {0x0F1EF0, "N57", diesel, 0},
        {0x0F1F70, "N47/N57", late_diesel, 0}, {0x0F1F80, "N47/N57", late_diesel, 0},
        {0x0F1F90, "N47", late_diesel, 0}, {0x0F1FA0, "N57", late_diesel, 0}};
    count = sizeof all / sizeof *all;
    return all;
}

// an engine that is not in the list gets no questions, as its numbers could mean something else
inline const Engine& find_engine(unsigned index) {
    static const Engine strange = {0, "not known", unknown, 0};
    unsigned count;
    const Engine* all = engines(count);
    for (unsigned i = 0; i < count; ++i)
        if (all[i].index == index) return all[i];
    return strange;
}
}
#endif