// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// reads the fields of nav.state, and what they mean for the drawing
#include "maps.hpp"
#include <stdlib.h>
#include <string.h>

namespace hud {
namespace {
// a field of the file, "name=value" at the start of a line; false when missing
bool field(const char* file, const char* name, char* place, size_t room) {
    const size_t length = strlen(name);
    for (const char* line = file; line && *line;) {
        const char* line_end = line + strcspn(line, "\r\n\t");
        if (!strncmp(line, name, length) && line[length] == '=') {
            const char *from = line + length + 1, *a = line_end;
            while (from < a && *from == ' ') ++from;
            while (a > from && a[-1] == ' ') --a;
            const size_t n = size_t(a - from) < room - 1 ? size_t(a - from) : room - 1;
            memcpy(place, from, n);
            place[n] = 0;
            return true;
        }
        line = *line_end ? line_end + 1 : 0;
    }
    place[0] = 0;
    return false;
}

int number(const char* file, const char* name, int missing = 0) {
    char text[16];
    char* rest;
    if (!field(file, name, text, sizeof text)) return missing;
    const long value = strtol(text, &rest, 10);
    return rest == text || *rest ? missing : int(value);
}

// UTF-8 to codes; a byte that makes no sense is skipped
int codes(const char* t, unsigned short* place, int room) {
    int n = 0;
    while (*t && n < room) {
        const unsigned char c = (unsigned char)*t++;
        const int more = c < 0x80 ? 0 : c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : -1;
        if (more < 0) continue;
        unsigned code = more == 0 ? c : c & (0x3f >> more);
        int i = 0;
        for (; i < more && (*t & 0xc0) == 0x80; ++i) code = code << 6 | (*t++ & 0x3f);
        if (i == more && code >= 32 && code < 0x10000) place[n++] = (unsigned short)code;
    }
    return n;
}

bool is_digit(char c) { return c >= '0' && c <= '9'; }

// "350" or "1,2"
bool is_distance(const char* t) {
    int n = 0;
    while (is_digit(t[n])) ++n;
    if (n < 1 || n > 4) return false;
    return !t[n] || ((t[n] == '.' || t[n] == ',') && is_digit(t[n + 1]) && !t[n + 2]);
}

// the phone's text; made from the metres when missing
void distance(const char* file, int metres, Step& p) {
    static const char* const unit[] = {"", "m", "km", "km", "mi", "mi", "ft", "yd"};
    char text[16];
    const int u = number(file, "unit");
    field(file, "dist_text", text, sizeof text);
    const char* mark = u > 0 && u < 8 ? unit[u] : "";
    if (!*mark || !is_distance(text)) {
        // kilometres with one rounded decimal
        const int tenths = (metres + 50) / 100;
        int n = 0;
        char digits[12];
        for (int v = metres < 1000 ? metres : tenths; v > 0 || !n; v /= 10) digits[n++] = char('0' + v % 10);
        int k = 0;
        while (n && k < 14) {
            if (metres >= 1000 && n == 1) text[k++] = ',';
            text[k++] = digits[--n];
        }
        text[k] = 0;
        mark = metres >= 1000 ? "km" : "m";
    }
    p.text_n = codes(text, p.text, 8);
    for (int i = 0; i < p.text_n; ++i)
        if (p.text[i] == '.') p.text[i] = ',';
    p.unit_n = codes(mark, p.unit, 3);
    if (metres < 0 && !is_distance(text)) p.text_n = 0;
}

// "1o,1o,3h": the shape, and h for one to take; a single malformed one and none is drawn
int lanes(const char* t, Lane* place) {
    int n = 0;
    while (*t) {
        if (*t == ',') {
            ++t;
            continue;
        }
        if (n == most_lanes || !is_digit(*t) || (t[1] != 'o' && t[1] != 'h') || (t[2] && t[2] != ',')) return 0;
        const int shape = *t - '0';
        place[n].side = shape < 2 ? 0 : shape % 2 ? 1 : -1;
        place[n++].good = t[1] == 'h';
        t += 2;
    }
    return n;
}

// the turns: angles for 3 to 28, odd ones to the left
float angle_of(int kind) {
    static const short degrees[] = {45, 45, 90, 135, 178, 35, 90, 135, 178, 35, 45, 35, 35};
    return float(kind % 2 ? -degrees[(kind - 3) / 2] : degrees[(kind - 3) / 2]);
}
}

bool parse_step(const char* file, Step& p) {
    memset(&p, 0, sizeof p);
    if (number(file, "status") != 1) return false;
    const int kind = number(file, "type"), metres = number(file, "dist_m", -1);
    char text[200];
    p.metres = metres >= 0 ? metres : 99999;
    distance(file, metres, p);
    if (field(file, "road", text, sizeof text)) p.road_n = codes(text, p.road, longest_road);
    if (field(file, "lanes", text, sizeof text)) p.lanes_n = lanes(text, p.lanes);
    // 44 and 46: in the roundabout already and about to leave it, outwards; Maps gives no angle
    const bool exit_way = kind == 44 || kind == 46, circle = (kind >= 30 && kind <= 35) || kind == 43 || kind == 45;
    // a kind the phone does not explain becomes no arrow: the road and the distance stay
    p.kind = kind >= 3 && kind <= 28 ? turn : kind == 1 || kind == 2 || (kind >= 36 && kind <= 38) ? straight : unknown;
    if (p.kind == turn) p.angle = angle_of(kind);
    if (exit_way) {
        p.kind = turn;
        p.angle = kind == 44 ? -45 : 45;
    } else if (circle) {
        // the angle counts from the road one comes from; without it the ring is drawn and no exit
        const bool clockwise = kind == 32 || kind == 33 || kind == 43;
        p.kind = number(file, "has_angle") ? round : ring;
        const int angle = number(file, "angle", 180);
        if (p.kind == round) p.angle = float(clockwise ? angle - 180 : 180 - angle);
    } else if (kind >= 39 && kind <= 42) {
        p.kind = arrival;
        p.lanes_n = 0;
    }
    return true;
}
}
