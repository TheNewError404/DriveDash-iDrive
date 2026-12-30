// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the arrow of a turn
#include "road.hpp"

namespace hud {
void Road::draw(const Step& p, bool with_lanes, bool dashes, bool brief) {
    f_.wipe();
    const int mine = with_lanes ? lane(p) : -1;
    if (mine >= 0) crossing(p, mine, dashes);
    else simple(p, left, middle - 14);
    remaining(p);
    road_name(p, brief);
}

void Road::arrow(const Point* way, int n, float width, float tip_length, float tip_width, float taper) {
    Point shaft[points], edge[2 * points + 3];
    float entire = 0, done = 0;
    for (int i = 0; i + 1 < n; ++i) entire += gap(way[i], way[i + 1]);
    const float keep = entire - tip_length;
    int m = 0;
    shaft[m++] = way[0];
    for (int i = 0; i + 1 < n && m < points; ++i) {
        const float step = gap(way[i], way[i + 1]);
        if (done + step >= keep) {
            const float part = (keep - done) / step;
            const Point q = {way[i].x + (way[i + 1].x - way[i].x) * part,
                             way[i].y + (way[i + 1].y - way[i].y) * part};
            shaft[m++] = q;
            break;
        }
        done += step;
        shaft[m++] = way[i + 1];
    }
    const Point tip = way[n - 1], neck = shaft[m - 1];
    done = 0;
    for (int i = 0; i < m; ++i) {
        const Point &a = shaft[i ? i - 1 : 0], &b = shaft[i + 1 < m ? i + 1 : m - 1];
        const float d = gap(a, b), sx = (b.y - a.y) / d, sy = -(b.x - a.x) / d;
        if (i) done += gap(shaft[i], shaft[i - 1]);
        const float half = width / 2 * (1 + (taper - 1) * done / keep);
        edge[i].x = shaft[i].x + sx * half;
        edge[i].y = shaft[i].y + sy * half;
        edge[2 * m + 2 - i].x = shaft[i].x - sx * half;
        edge[2 * m + 2 - i].y = shaft[i].y - sy * half;
    }
    const float d = gap(neck, tip);
    const float sx = (tip.y - neck.y) / d * tip_width / 2, sy = -(tip.x - neck.x) / d * tip_width / 2;
    const Point head[] = {{neck.x + sx, neck.y + sy}, tip, {neck.x - sx, neck.y - sy}};
    for (int i = 0; i < 3; ++i) edge[m + i] = head[i];
    fill(edge, 2 * m + 3, white);
}

void Road::bend(float angle, float centre) {
    const float radius = 9, arm = 17, sign = angle < 0 ? -1.0f : 1.0f;
    const float a = radians(fabsf(angle) < 178 ? fabsf(angle) : 178);
    const float peak = radius * sinf(a < 1.5707963f ? a : 1.5707963f) + (cosf(a) > 0 ? cosf(a) : 0) * arm;
    const float stem = base - top - peak - (fabsf(angle) > 45 ? 8 : 0);
    Point p[15] = {{0, 0}, {0, -stem}};
    for (int i = 1; i < 13; ++i) {
        p[i + 1].x = sign * radius * (1 - cosf(a * i / 12));
        p[i + 1].y = -stem - radius * sinf(a * i / 12);
    }
    p[14].x = p[13].x + sign * arm * sinf(a);
    p[14].y = p[13].y - arm * cosf(a);
    float least = 0, most = 0;
    for (int i = 0; i < 15; ++i) {
        least = p[i].x < least ? p[i].x : least;
        most = p[i].x > most ? p[i].x : most;
    }
    for (int i = 0; i < 15; ++i) {
        p[i].x += centre - (least + most) / 2;
        p[i].y += base;
    }
    arrow(p, 15, 8, 12, 19);
}

void Road::circle(const Step& p, float x) {
    const float radius = 12.5f, y = top + 21;
    Point q[73];
    for (int i = 0; i < 73; ++i) q[i] = on_circle(x, y, radius, i * 5.0f);
    stroke(q, 73, 5.5f, unlit);
    q[0].x = q[1].x = x;
    q[0].y = base;
    q[1].y = y + radius + 3;
    if (p.kind == ring) {
        stroke(q, 2, 6.5f, white);
        return;
    }
    const float exit_way = p.angle - 360 * floorf(p.angle / 360);
    const float end_turn = exit_way < 180 ? exit_way : exit_way - 360;
    for (int i = 0; i < 40; ++i) q[2 + i] = on_circle(x, y, radius, 180 + (end_turn - 180) * i / 39);
    q[42] = on_circle(x, y, radius + 17, exit_way);
    arrow(q, 43, 6.5f, 11, 16);
}

Point Road::on_circle(float x, float y, float radius, float degrees) {
    const Point p = {x + radius * sinf(radians(degrees)), y - radius * cosf(radians(degrees))};
    return p;
}

void Road::simple(const Step& p, float from, float a) {
    const float c = (from + a) / 2;
    const Point up[] = {{c, base}, {c, top}}, flag[] = {{c - 6, top}, {c + 17, top + 10}, {c - 6, top + 20}};
    switch (p.kind) {
        case turn: bend(p.angle, c); break;
        case round: case ring: circle(p, c - 8 * sinf(radians(p.angle))); break;
        case straight: arrow(up, 2, 8, 14, 20); break;
        case arrival: box(c - 9, top, c - 6, base, white); fill(flag, 3, white); break;
        case unknown: break;
    }
}
}
