// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// draws one of the page's three parts: the best runs in two tables, or the last pull and braking
#ifndef APPS_MY_DASHBOARD_CHRONO_SCENE_HPP
#define APPS_MY_DASHBOARD_CHRONO_SCENE_HPP
#include "apps/my-dashboard/chrono/gauge.hpp"
#include "apps/my-dashboard/chrono/view.hpp"

namespace chrono {
enum { parts = 3 };

// the parts lie side by side; the two outer ones hold a side each
inline int part_left(int part) {
    static const short all[parts] = {0, 354, 680};
    return all[part];
}
inline int part_size(int part) { return part == 1 ? 326 : int(part_width); }

class Scene {
public:
    Scene() { memset(lit_, -1, sizeof lit_); }

    // false when a font lacks a character
    bool draw(Canvas& canvas, const View& view, int part) {
        Pen pen(canvas, stencil_, halo_);
        if (lit_[part] != view.look) {
            Canvas behind(grounds_[part], canvas.left(), canvas.width());
            behind.clear();
            ground(behind, view.look);
            lit_[part] = view.look;
        }
        memcpy(canvas.row(0), grounds_[part], sizeof(unsigned) * canvas.width() * page_height);
        if (view.look == look_best) {
            table(pen, view.rows, false);
            table(pen, view.rows + pulls, true);
        } else if (part == 1) {
            Gauge(pen, view.centre).draw();
        } else {
            WingArt(pen, view.wings[part == 2], part == 2).draw();
        }
        return !pen.missing;
    }

    // what this part shows, to tell whether it has to be drawn again
    static bool same(const View& a, const View& b, int part) {
        if (a.look != b.look) return false;
        if (a.look == look_best) return !memcmp(a.rows, b.rows, sizeof a.rows);
        if (part == 1) return !memcmp(&a.centre, &b.centre, sizeof a.centre);
        return !memcmp(&a.wings[part == 2], &b.wings[part == 2], sizeof a.wings[0]);
    }

private:
    struct Light {
        unsigned color;
        short x, y, across, down;
        float strength;
    };

    // blue on the left and red on the right, brighter on the side of a run; they fade out before the page's edges
    static void ground(Canvas& canvas, int look) {
        static const float lefts[] = {0.55f, 0.75f, 0.2f, 0.55f}, rights[] = {0.5f, 0.2f, 0.75f, 0.5f};
        const float left = lefts[look], right = rights[look];
        const Light lights[] = {{0x0b3a86, 190, 290, 330, 230, left}, {0x7a1420, 844, 290, 330, 230, right},
                                {look == look_pulling ? 0x0b3a86u : 0x7a1420u, 517, 180, 230, 230, 0.75f}};
        const int count = look == look_pulling || look == look_braking ? 3 : 2;
        for (int i = 0; i < count; ++i) {
            const Light& l = lights[i];
            for (int y = l.y - l.down > 0 ? l.y - l.down : 0; y < page_height && y < l.y + l.down; ++y) {
                const float down = float(y - l.y) / l.down, fade = edge(y, page_height) * l.strength / 255;
                unsigned* out = canvas.row(y);
                for (int x = 0; x < canvas.width(); ++x) {
                    const float across = float(x + canvas.left() - l.x) / l.across;
                    const float away = across * across + down * down;
                    if (away > 0.504f) continue;
                    const float cover = (181 - 255 * root(away)) * fade * edge(x + canvas.left(), page_width);
                    if (cover > 0) out[x] = over(out[x], l.color, unsigned(cover * 256));
                }
            }
        }
    }

    // a soft step 26 pixels inside either edge
    static float edge(int at, int size) {
        const float inside = float(at < size - 1 - at ? at : size - 1 - at) - 26;
        if (inside > 50) return 1;
        const float x = inside / 50, turn = x < -1 ? -1 : x;
        return 0.5f + 0.25f * (3 * turn - turn * turn * turn);
    }

    static void table(Pen& pen, const Row* rows, bool brake) {
        enum { left_column = 130, column = 117, squares = 8 };
        static const char* const heads[] = {"1st", "2nd", "3rd"};
        const int left = brake ? 553 : 1;
        const Palette t = palette(brake);
        const float wide = pen.text(left, 30, brake ? "Brake" : "Pull", n34, ink);
        pen.text(left + wide + 9, 30, speed_unit, n26, grey);
        pen.shine(4);
        for (int r = 0; r < pulls; ++r)
            for (int k = 0; k < rows[r].lit[0]; ++k)
                pen.lit(left + left_column + k * 13.5f, 103 + r * 70, 10.5f, 10.5f);
        pen.glow(t.glow, 9, 0.5f);
        for (int c = 0; c < places; ++c) {
            const int x = left + left_column + c * column;
            pen.text(x, 30, heads[c], n28, c ? unsigned(grey) : t.bright);
            for (int r = 0; r < pulls; ++r) {
                const float base = 92 + r * 70;
                const char* value = rows[r].values[c].text;
                if (!c) pen.text(left, base, rows[r].span.text, n36, *value ? unsigned(ink) : unsigned(faint));
                const unsigned shade = c ? unsigned(white) : t.bright;
                if (*value) pen.figure(x, base, value, b46, brake ? way_unit : "s", n26, shade);
                else pen.number(x + Pen::number_wide(b46, "-"), base, "-", b46, faint);
                for (int k = 0; k < squares; ++k) {
                    const float share = root((k + 1) / 8.0f);
                    const unsigned on = mix(mix(t.dark, t.bright, share * root(share)), unlit, c ? 0.35f : 0);
                    pen.canvas.box(x + k * 13.5f, base + 11, 10.5f, 10.5f, k < rows[r].lit[c] ? on : unsigned(unlit));
                }
            }
        }
    }

    Stencil stencil_;
    Halo halo_;
    int lit_[parts];  // the look that each background was made for
    unsigned grounds_[parts][part_width * page_height];
};
}
#endif
