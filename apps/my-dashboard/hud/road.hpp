// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the directions of Maps under the bar: arrows, roundabouts, lanes, distance and the name of the road
#ifndef APPS_MY_DASHBOARD_HUD_ROAD_HPP
#define APPS_MY_DASHBOARD_HUD_ROAD_HPP
#include "sheet.hpp"
#include "maps.hpp"

namespace hud {
static const Ink white = {244, 246, 248}, asphalt = {36, 40, 45}, markings = {120, 126, 134}, unlit = {74, 82, 92},
                   route = {0, 82, 158}, green = {0, 118, 62}, blue = {0, 88, 170};

class Road {
public:
    enum { top = 50, base = 95, left = 106, middle = 188, right = 246, margin = 57, near = 300, points = 72 };

    explicit Road(Sheet& f) : f_(f) {}

    // the lanes are drawn when they are there and agree with the turn, otherwise the arrow stays
    void draw(const Step& p, bool with_lanes, bool dashes, bool brief);

private:
    static float radians(float degrees) { return degrees * 0.017453293f; }
    static float gap(const Point& a, const Point& b) {
        const float x = b.x - a.x, y = b.y - a.y;
        return sqrtf(x * x + y * y);
    }

    void fill(const Point* p, int n, const Ink& t) {
        f_.polygon(p, n);
        f_.spread(t);
    }
    void box(float x0, float y0, float x1, float y1, const Ink& t) {
        const Point p[] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
        fill(p, 4, t);
    }
    void stroke(const Point* p, int n, float width, const Ink& t) {
        f_.polyline(p, n, width);
        f_.spread(t);
    }

    // an arrow along a way: its shaft can taper, its tip is on the last point
    void arrow(const Point* way, int n, float width, float tip_length, float tip_width, float taper = 1);

    // straight up, a bend, and off in the new direction; then centred in its space
    void bend(float angle, float centre);

    // anticlockwise, as where one drives on the right: in from below and off to the right
    void circle(const Step& p, float x);
    static Point on_circle(float x, float y, float radius, float degrees);

    void simple(const Step& p, float from, float a);

    // the lane of the arrow: one to take, bent to the side of the turn; -1 when the lanes do not agree with it
    static int lane(const Step& p);

    // the lanes in perspective: those to take in blue, with the arrow along them
    struct View {
        float centre, shift, width;
        int count;
        // u in lanes from the left, t from 0 at the bottom to 1 at the top
        Point point(float u, float t, int side) const {
            const float beyond = t > 0.3f ? (t - 0.3f) / 0.7f : 0;
            const float across = (u - count / 2.0f) * width * (1 - 0.6f * t);
            const Point p = {centre + shift * 0.6f * t + across + side * 30 * powf(beyond, 1.7f),
                             base - (base - top + 2) * t};
            return p;
        }
    };
    void crossing(const Step& p, int mine, bool dashes);
    void edge(const View& v, int side, int i, bool outer, bool dashes);

    // the distance, with a bar that gets shorter over the last metres
    void remaining(const Step& p);

    // the road number before the name: A4, SS 11, SP35; returns how many characters it takes
    static int plate_of(const Step& p, unsigned short* written, int& n);

    void road_name(const Step& p, bool brief);

    Sheet& f_;
};
}
#endif
