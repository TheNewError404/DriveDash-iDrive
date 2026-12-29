// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the speed over a pull's time or a braking's way: squares under a thin line, bright where the interval was timed
#ifndef APPS_MY_DASHBOARD_CHRONO_CHART_HPP
#define APPS_MY_DASHBOARD_CHRONO_CHART_HPP
#include "apps/my-dashboard/chrono/pen.hpp"
#include "apps/my-dashboard/chrono/view.hpp"

namespace chrono {
class Chart {
public:
    Chart(Pen& pen, const Wing& wing, bool brake)
        : pen_(pen), wing_(wing), colors_(palette(brake)), brake_(brake), left_(brake ? wing_other : page_left),
          fade_(wing.awake ? 0 : 0.55f) {}

    void draw() {
        ground();
        if (!wing_.done) return;
        shape();
        if (wing_.awake) under();
        squares();
        for (int i = 0; i < 2; ++i) mark(i);
        if (wing_.awake) shimmer();
        line();
        if (wing_.done < 1000) pen_.canvas.disc(left_ + end(), height(end()), 5, dim(white));
        zone();
    }

private:
    enum { top = 132, tall = 182, bottom = top + tall, width = wing_width - 3 };
    enum { step = 14, side = 11, across = 24, up = 13 };

    unsigned dim(unsigned color) const { return mix(color, night, fade_); }
    float end() const { return width * wing_.done / 1000.0f; }

    // the line's place on the page, x from the chart's left edge
    float height(float x) const {
        const float at = x < 0 ? 0 : x > width ? float(width) : x;
        const int i = int(at);
        return edges_[i] + (edges_[i < width ? i + 1 : i] - edges_[i]) * (at - i);
    }

    void shape() {
        const float whole = end();
        for (int x = 0; x <= width; ++x) {
            float at = whole > 0 ? x / whole * points : 0;
            at = at > points ? float(points) : at;
            const int i = int(at), next = i < points ? i + 1 : i;
            const float high = (wing_.curve[i] + (wing_.curve[next] - wing_.curve[i]) * (at - i)) / 1000;
            edges_[x] = bottom - 2 - (high < 0 ? 0 : high > 1 ? 1 : high) * (tall - 8);
        }
    }

    // dots where nothing is lit
    void ground() {
        for (int c = 0; c < across; ++c)
            for (int r = 0; r < up; ++r)
                pen_.canvas.box(left_ + c * step + 4, bottom - r * step - 10, 2.75f, 2.75f, dim(0x2b394d));
    }

    void under() {
        pen_.shine(4);
        for (int x = 0; x < end(); x += 4) pen_.lit(left_ + x, height(x + 2), 4, bottom - height(x + 2));
        pen_.glow(colors_.glow, 14, 0.3f);
    }

    void squares() {
        for (int r = 0; r < up; ++r) {
            const float share = root(float(r + 1) / up), fourth = root(share);
            const unsigned tone = dim(mix(colors_.dark, colors_.bright, share * fourth * root(fourth)));
            const float low = bottom - (r + 1) * step + side, high = low - side;
            for (int x = 0; x < width && x < end(); ++x) {
                const float line = height(x + 0.5f);
                if (x % step < side && line < low) pen_.canvas.column(left_ + x, line > high ? line : high, low, tone);
            }
        }
    }

    // a speed that counts: a thin line down, a dot and the number in the empty space above
    void mark(int i) {
        const int at = wing_.zone[i];
        if (wing_.marks[i].empty() || at > wing_.done) return;
        const float x = width * at / 1000.0f, y = height(x);
        const char* text = wing_.marks[i].text;
        pen_.canvas.box(left_ + x - 0.75f, y, 1.5f, bottom - y, mix(white, night, wing_.awake ? 0.25f : fade_));
        pen_.canvas.disc(left_ + x, y, 4.5f, dim(white));
        const float wide = Pen::wide(n28, text);
        float from = brake_ ? x + 9 : x - 9 - wide;
        if (from < 0) from = 0;
        if (from + wide > width) from = width - wide;
        pen_.text(left_ + from, y - 8, text, n28, dim(white));
    }

    // how thick the line is in a column where it climbs by so much
    static float thick(float climb) { return 3.2f * root(1 + climb * climb); }

    void shimmer() {
        pen_.shine(2);
        for (int x = 0; x < end(); x += 2) {
            const float a = height(x), b = height(x + 2), high = thick((b - a) / 2) + 1;
            pen_.lit(left_ + x, (a + b - high) / 2, 2, high);
        }
        pen_.glow(colors_.bright, 4, 0.8f);
    }

    void line() {
        const unsigned color = dim(white);
        for (int x = 0; x < width && x < end(); ++x) {
            const float climb = size_of(height(x + 1) - height(x)), middle = (height(x) + height(x + 1)) / 2;
            const float high = thick(climb), soft = climb > 1 ? climb : 1, most = high < soft ? high / soft : 1;
            const float reach = (high + soft) / 2;
            for (int y = int(middle - reach) - 1; y <= middle + reach; ++y) {
                const float cover = (reach - size_of(y + 0.5f - middle)) / soft;
                pen_.canvas.dot(left_ + x, y, color, cover < most ? cover : most);
            }
        }
    }

    // the squares outside the timed interval step back
    void zone() {
        if (wing_.zone[1] <= wing_.zone[0]) return;
        const float strength = wing_.awake ? 0.6f : 0.35f;
        const float from = width * wing_.zone[0] / 1000.0f, to = width * wing_.zone[1] / 1000.0f;
        for (int x = 0; x < width && x < end(); ++x) {
            const float before = from - x, after = x + 1 - to;
            const float part = (before > 0 ? before : 0) + (after > 0 ? after : 0);
            if (part > 0)
                pen_.canvas.column(left_ + x, height(x + 0.5f) + 4, bottom, night, strength * (part < 1 ? part : 1));
        }
    }

    Pen& pen_;
    const Wing& wing_;
    const Palette colors_;
    const bool brake_;
    const int left_;
    const float fade_;
    float edges_[width + 1];
};
}
#endif
