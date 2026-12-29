// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// soft light around shapes: a coarse mask, blurred three times with a box and spread over the pixels again
#ifndef APPS_MY_DASHBOARD_CHRONO_HALO_HPP
#define APPS_MY_DASHBOARD_CHRONO_HALO_HPP
#include "apps/my-dashboard/chrono/canvas.hpp"
#include "apps/my-dashboard/chrono/stencil.hpp"

namespace chrono {
class Halo {
public:
    // step: the page's pixels to one of the mask, 4 for a wide light and 2 for a narrow one
    void begin(const Canvas& canvas, int step) {
        step_ = step;
        left_ = canvas.left() - margin;
        across_ = (canvas.width() + 2 * margin) / step + 2;
        down_ = (page_height + 2 * margin) / step + 2;
        x0_ = across_;
        y0_ = down_;
        x1_ = y1_ = 0;
        memset(mask_, 0, sizeof *mask_ * across_ * down_);
    }

    // shapes that do not overlap, or the light doubles
    void add(Stencil& stencil, const Point* points, int n) {
        Point moved[16];
        if (n > 16) return;
        for (int i = 0; i < n; ++i) {
            moved[i].x = points[i].x - left_;
            moved[i].y = points[i].y + margin;
        }
        if (!stencil.cut(moved, n, 1.0f / step_)) return;
        for (int j = 0; j < stencil.height; ++j) {
            float sum = 0;
            for (int i = 0; i < stencil.width; ++i)
                put(stencil.left + i, stencil.top + j, stencil.next(sum, i, j));
        }
    }

    void box(Stencil& stencil, float x, float y, float w, float h) {
        const Point p[] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}};
        add(stencil, p, 4);
    }

    // radius is a normal distribution's, in pixels of the page
    void blur(float radius) {
        const float r = radius / step_;
        const int half = int(root(4 * r * r + 1) / 2);
        const int spread = 3 * half + 1;
        if (x1_ < x0_) return;
        x0_ = x0_ > spread ? x0_ - spread : 0;
        y0_ = y0_ > spread ? y0_ - spread : 0;
        x1_ = x1_ + spread < across_ - 1 ? x1_ + spread : across_ - 1;
        y1_ = y1_ + spread < down_ - 1 ? y1_ + spread : down_ - 1;
        for (int turn = 0; turn < 3; ++turn) {
            for (int j = y0_; j <= y1_; ++j) smooth(mask_ + j * across_ + x0_, 1, x1_ - x0_ + 1, half);
            for (int i = x0_; i <= x1_; ++i) smooth(mask_ + y0_ * across_ + i, across_, y1_ - y0_ + 1, half);
        }
    }

    // between the mask's points in whole parts of 2 * step_
    void lay(Canvas& canvas, unsigned color, float strength) const {
        const int unit = 2 * step_, start = 2 * margin + 1 - step_, power = int(strength * 256);
        const int shift = full_bits + (step_ == 4 ? 6 : 4);
        for (int y = 0; y < page_height; ++y) {
            const int v = 2 * y + start, j = v / unit, down = v % unit;
            if (j < y0_ - 1 || j > y1_) continue;
            const int *up = mask_ + j * across_, *low = up + across_;
            unsigned* out = canvas.row(y);
            int right = 0;
            for (int i = x0_ ? x0_ - 1 : 0; i <= x1_ && right < canvas.width(); ++i) {
                const int a = up[i] * (unit - down) + low[i] * down, b = up[i + 1] * (unit - down) + low[i + 1] * down;
                const int first = (i * unit - start + 1) / 2;
                right = first + step_ < canvas.width() ? first + step_ : canvas.width();
                if (!(a | b)) continue;
                for (int x = first < 0 ? 0 : first; x < right; ++x) {
                    const int across = 2 * x + start - i * unit;
                    const int alpha = ((a * (unit - across) + b * across) >> 4) * power >> (shift - 4);
                    if (alpha) out[x] = over(out[x], color, alpha > 256 ? 256 : alpha);
                }
            }
        }
    }

private:
    enum { margin = 44, most = ((part_width + 2 * margin) / 2 + 2) * ((page_height + 2 * margin) / 2 + 2),
           full_bits = 12, full = 1 << full_bits };

    void put(int i, int j, float cover) {
        if (i < 0 || i >= across_ || j < 0 || j >= down_ || cover <= 0) return;
        int& m = mask_[j * across_ + i];
        m += int(cover * full);
        m = m > full ? int(full) : m;
        x0_ = i < x0_ ? i : x0_;
        x1_ = i > x1_ ? i : x1_;
        y0_ = j < y0_ ? j : y0_;
        y1_ = j > y1_ ? j : y1_;
    }

    // the mean of 2 * half + 1 values, with nothing beyond the ends
    static void smooth(int* values, int pace, int n, int half) {
        int line[(page_height + part_width) / 2 + margin];
        for (int i = 0; i < n; ++i) line[i] = values[i * pace];
        const int share = 16384 / (2 * half + 1);
        int sum = 0;
        for (int i = 0; i < half && i < n; ++i) sum += line[i];
        for (int i = 0; i < n; ++i) {
            if (i + half < n) sum += line[i + half];
            values[i * pace] = (sum * share + 8192) >> 14;
            if (i >= half) sum -= line[i - half];
        }
    }

    int step_, left_, across_, down_, x0_, y0_, x1_, y1_;  // the filled part of the mask, both ends included
    int mask_[most];
};
}
#endif