// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// from Android Auto's file nav.state to the step to draw; the numbers of the turns are Android's own for cars
#ifndef APPS_MY_DASHBOARD_HUD_MAPS_HPP
#define APPS_MY_DASHBOARD_HUD_MAPS_HPP

namespace hud {
enum Kind { turn, round, ring, straight, arrival, unknown };  // ring: a roundabout with an unknown exit
struct Lane {
    signed char side;  // -1 left, 1 right
    bool good;
};
enum { most_lanes = 8, longest_road = 60 };

struct Step {
    Kind kind;
    float angle;  // degrees, positive to the right
    int metres;
    unsigned short text[8], unit[3], road[longest_road];
    int text_n, unit_n, road_n, lanes_n;
    Lane lanes[most_lanes];
};

// false when the phone does not guide or finds a new route: the bar stays alone, without a turn that is wrong by now
bool parse_step(const char* file, Step& p);
}
#endif
