// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the lanes of a junction, in perspective
#include "road.hpp"

namespace hud {
int Road::lane(const Step& p) {
    if ((p.kind != turn && p.kind != straight) || fabsf(p.angle) > 150) return -1;
    const int side = p.kind == straight ? 0 : p.angle > 0 ? 1 : -1;
    int good[most_lanes], n = 0;
    for (int i = 0; i < p.lanes_n; ++i)
        if (p.lanes[i].good && p.lanes[i].side == side) good[n++] = i;
    return !n ? -1 : side > 0 ? good[n - 1] : side < 0 ? good[0] : good[n / 2];
}

void Road::crossing(const Step& p, int mine, bool dashes) {
    int lean = 0;
    for (int i = 0; i < p.lanes_n; ++i) lean += p.lanes[i].side;
    View v;
    v.count = p.lanes_n;
    v.width = (middle - left) * 0.76f / v.count < 17 ? (middle - left) * 0.76f / v.count : 17;
    v.shift = lean > 0 ? -8.0f : lean < 0 ? 8.0f : 0;
    const float half = v.count * v.width / 2, rightmost = middle - 5 - half;
    v.centre = (left + middle) / 2.0f + v.shift;
    if (v.centre < left + half) v.centre = left + half;
    if (v.centre > rightmost) v.centre = rightmost;
    for (int i = 0; i < v.count; ++i) {
        Point q[50];
        for (int k = 0; k < 25; ++k) {
            q[k] = v.point(i, k / 24.0f, p.lanes[i].side);
            q[49 - k] = v.point(i + 1, k / 24.0f, p.lanes[i].side);
        }
        fill(q, 50, p.lanes[i].good ? route : asphalt);
    }
    for (int from = 0, a; from < v.count; from = a) {
        for (a = from + 1; a < v.count && p.lanes[a].side == p.lanes[from].side;) ++a;
        for (int i = from; i <= a; ++i) edge(v, p.lanes[from].side, i, i == from || i == a, dashes);
    }
    Point q[25];
    for (int k = 0; k < 25; ++k) q[k] = v.point(mine + 0.5f, k / 24.0f * 0.86f, p.lanes[mine].side);
    arrow(q, 25, v.width * 0.6f, 10, 13, 0.6f);
}

void Road::edge(const View& v, int side, int i, bool outer, bool dashes) {
    const bool outside = i == 0 || i == v.count;
    Point q[25];
    int n = 0;
    for (int k = 0; outer && k < 25; ++k)
        if (outside || k / 24.0f >= 0.3f) q[n++] = v.point(i, k / 24.0f, side);
    if (n) stroke(q, n, 1.2f, markings);
    static const float part[] = {0.02f, 0.22f, 0.42f, 0.6f, 0.76f};
    for (int k = 0; !outside && dashes && k < 5; ++k) {
        if (part[k] >= (outer ? 0.3f : 0.98f)) continue;
        q[0] = v.point(i, part[k], side);
        q[1] = v.point(i, part[k] + 0.1f * (1 - 0.5f * part[k]), side);
        stroke(q, 2, 1.1f, markings);
    }
}
}
