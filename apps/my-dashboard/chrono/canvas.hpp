// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one part of the page as pixels with their colours multiplied by alpha, and the shapes with straight or round edges
#ifndef APPS_MY_DASHBOARD_CHRONO_CANVAS_HPP
#define APPS_MY_DASHBOARD_CHRONO_CANVAS_HPP
#include "apps/my-dashboard/chrono/maths.hpp"
#include <string.h>

namespace chrono {
enum { page_width = 1034, page_height = 396, part_width = 354 };

inline unsigned mix(unsigned a, unsigned b, float part) {
    unsigned out = 0;
    for (int shift = 0; shift < 24; shift += 8) {
        const int low = a >> shift & 255, high = b >> shift & 255;
        out |= unsigned(low + (high - low) * part + 0.5f) << shift;
    }
    return out;
}

// color over the pixel below it; alpha goes up to 256
inline unsigned over(unsigned below, unsigned color, unsigned alpha) {
    const unsigned keep = 256 - alpha, pair = 0xff00ff;
    const unsigned rb = (((below & pair) * keep + (color & pair) * alpha + 0x800080) >> 8) & pair;
    const unsigned ag = ((below >> 8 & pair) * keep + ((color >> 8 & 255) | 0xff0000) * alpha + 0x800080) & 0xff00ff00;
    return rb | ag;
}

// coordinates are those of the page; what lies outside this part is left out
class Canvas {
public:
    Canvas(unsigned* pixels, int left, int width) : pixels_(pixels), left_(left), width_(width) {}

    int left() const { return left_; }
    int width() const { return width_; }
    unsigned* row(int y) { return pixels_ + y * width_; }
    void clear() { memset(pixels_, 0, sizeof(unsigned) * width_ * page_height); }

    void dot(int x, int y, unsigned color, float cover) {
        x -= left_;
        if (x < 0 || x >= width_ || y < 0 || y >= page_height || cover <= 0) return;
        unsigned& p = pixels_[y * width_ + x];
        p = over(p, color, cover >= 1 ? 256 : unsigned(cover * 256));
    }

    // a rectangle whose edges may lie inside a pixel
    void box(float x, float y, float w, float h, unsigned color, float strength = 1) {
        const float right = x + w, low = y + h;
        for (int j = below(y); j < low; ++j) {
            const float down = part(j, y, low) * strength;
            for (int i = below(x); i < right; ++i) dot(i, j, color, down * part(i, x, right));
        }
    }

    // one column of pixels from top to bottom
    void column(int x, float top, float bottom, unsigned color, float strength = 1) {
        for (int j = below(top); j < bottom; ++j) dot(x, j, color, part(j, top, bottom) * strength);
    }

    void disc(float x, float y, float radius, unsigned color) { round(x, y, -2, radius, color); }
    void ring(float x, float y, float radius, float wide, unsigned color) {
        round(x, y, radius - wide / 2, radius + wide / 2, color);
    }
private:
    void round(float x, float y, float near, float far, unsigned color) {
        for (int j = below(y - far) - 1; j <= y + far + 1; ++j)
            for (int i = below(x - far) - 1; i <= x + far + 1; ++i) {
                const float dx = i + 0.5f - x, dy = j + 0.5f - y, away = root(dx * dx + dy * dy);
                const float cover = (away - near < far - away ? away - near : far - away) + 0.5f;
                dot(i, j, color, cover);
            }
    }

    static float part(int i, float first, float end) {
        const float a = first > i ? first : i, b = end < i + 1 ? end : i + 1;
        return b > a ? b - a : 0;
    }

    unsigned* pixels_;
    int left_, width_;
};
}
#endif
