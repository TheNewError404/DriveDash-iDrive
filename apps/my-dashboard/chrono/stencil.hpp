// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the exact coverage of a polygon's pixels
#ifndef APPS_MY_DASHBOARD_CHRONO_STENCIL_HPP
#define APPS_MY_DASHBOARD_CHRONO_STENCIL_HPP
#include "apps/my-dashboard/chrono/maths.hpp"
#include <string.h>

namespace chrono {
struct Point {
    float x, y;
};

// the pixels of one polygon: every edge leaves its signed area where it passes, their sum along a row is the coverage
class Stencil {
public:
    enum { wide = 180, high = 64 };

    // false when it is larger than the stencil
    bool cut(const Point* p, int n, float scale = 1) {
        float x0 = p[0].x, y0 = p[0].y, x1 = x0, y1 = y0;
        for (int i = 1; i < n; ++i) {
            x0 = p[i].x < x0 ? p[i].x : x0;
            y0 = p[i].y < y0 ? p[i].y : y0;
            x1 = p[i].x > x1 ? p[i].x : x1;
            y1 = p[i].y > y1 ? p[i].y : y1;
        }
        left = below(x0 * scale);
        top = below(y0 * scale);
        width = above(x1 * scale) - left;
        height = above(y1 * scale) - top;
        if (width > wide || height > high) return false;
        for (int j = 0; j < height; ++j) memset(cells_[j], 0, sizeof(float) * (width + 2));
        for (int i = 0; i < n; ++i) {
            const Point &a = p[i], &b = p[(i + 1) % n];
            const Point from = {a.x * scale - left, a.y * scale - top}, to = {b.x * scale - left, b.y * scale - top};
            if (from.y < to.y) edge(from, to, 1);
            else if (from.y > to.y) edge(to, from, -1);
        }
        return true;
    }

    // one row's coverage, to be called for its pixels from left to right with sum starting at 0
    float next(float& sum, int x, int y) const {
        sum += cells_[y][x];
        const float cover = sum < 0 ? -sum : sum;
        return cover > 1 ? 1 : cover;
    }

    int left, top, width, height;

private:
    void edge(const Point& a, const Point& b, float way) {
        const float slope = (b.x - a.x) / (b.y - a.y);
        float x = a.x;
        for (int y = int(a.y); y < height && y < b.y; ++y) {
            const float upper = y > a.y ? y : a.y, lower = y + 1 < b.y ? y + 1 : b.y;
            const float next = x + slope * (lower - upper), area = (lower - upper) * way;
            if (x < next) spread(cells_[y], x, next, area);
            else spread(cells_[y], next, x, area);
            x = next;
        }
    }

    // an edge that crosses the row from x0 to x1
    static void spread(float* row, float x0, float x1, float area) {
        x0 = x0 < 0 ? 0 : x0;
        const int first = int(x0), last = above(x1);
        if (last <= first + 1) {
            const float middle = (x0 + x1) / 2 - first;
            row[first] += area * (1 - middle);
            row[first + 1] += area * middle;
            return;
        }
        // the share of the edge left of each pixel's far side, by the trapezoids under it
        float done = 0;
        for (int i = first; i < last; ++i) {
            const float a = x0 > i ? x0 - i : 0, b = x1 < i + 1 ? x1 - i : 1, share = (b - a) / (x1 - x0);
            const float inside = share * (1 - (a + b) / 2);
            row[i] += area * (inside + done);
            done = share - inside;
        }
        row[last] += area * done;
    }

    float cells_[high][wide + 2];
};
}
#endif
