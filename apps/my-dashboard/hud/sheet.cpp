// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// polygons, lines and letters, sampled six by six times for each pixel
#include "sheet.hpp"

namespace hud {
void Sheet::polygon(const Point* p, int n) {
    int x[corners], y[corners], top = high * samples, bottom = 0;
    if (n > corners) return;
    for (int i = 0; i < n; ++i) {
        x[i] = int(p[i].x * samples);
        y[i] = int(p[i].y * samples);
        if (y[i] < top) top = y[i];
        if (y[i] > bottom) bottom = y[i];
    }
    for (int row = top < 0 ? 0 : top; row <= bottom && row < high * samples; ++row) spans(x, y, n, row, bottom);
}

void Sheet::polyline(const Point* p, int n, float width) {
    // the edges are included, so one sample less
    const float half = (floorf(width * samples + 0.5f) - 1) / samples / 2;
    for (int i = 0; i + 1 < n; ++i) {
        const float dx = p[i + 1].x - p[i].x, dy = p[i + 1].y - p[i].y, length = sqrtf(dx * dx + dy * dy);
        if (length <= 0) continue;
        const float sx = -dy / length * half, sy = dx / length * half;
        const Point q[] = {{p[i].x + sx, p[i].y + sy}, {p[i + 1].x + sx, p[i + 1].y + sy},
                           {p[i + 1].x - sx, p[i + 1].y - sy}, {p[i].x - sx, p[i].y - sy}};
        polygon(q, 4);
        if (i) disc(p[i], half);
    }
}

const Glyph* Sheet::glyph(Font c, unsigned code) {
    const Series& s = fonts[c];
    int from = s.first, a = s.first + s.count;
    while (from < a) {
        const int middle = (from + a) / 2;
        if (glyphs[middle].code < code) from = middle + 1;
        else a = middle;
    }
    return from < s.first + s.count && glyphs[from].code == code ? &glyphs[from] : 0;
}

float Sheet::measure(const unsigned short* text, int n, Font c) {
    int sum = 0;
    for (int i = 0; i < n; ++i) sum += glyph(c, text[i]) ? glyph(c, text[i])->advance : 0;
    return float(sum) / samples;
}

void Sheet::letters(const unsigned short* text, int n, float x, float base, Font c) {
    int pen = int(floorf(x * samples + 0.5f));
    const int row = int(floorf(base * samples + 0.5f));
    for (int i = 0; i < n; ++i) {
        const Glyph* l = glyph(c, text[i]);
        if (!l) continue;
        const unsigned char* bit = glyph_bits + l->place;
        for (int j = 0; j < l->height; ++j, bit += (l->width + 7) / 8)
            for (int k = 0; k < l->width; ++k)
                if (bit[k >> 3] >> (k & 7) & 1) span(row + l->high + j, pen + l->left + k, pen + l->left + k);
        pen += l->advance;
    }
}

void Sheet::spread(const Ink& t) {
    const float colour[] = {float(t.r), float(t.g), float(t.b)};
    for (int y = first_ / samples; y <= last_ / samples && last_ >= 0; ++y) {
        for (int x = from_ / samples; x <= to_ / samples; ++x) {
            const int hits = covered(x, y);
            if (hits * 5 < samples * samples) continue;
            const float part = hits * 5 > 4 * samples * samples ? 1 : float(hits) / (samples * samples);
            for (int c = 0; c < 3; ++c) ink_[y][x][c] = ink_[y][x][c] * (1 - part) + colour[c] * part;
        }
    }
    for (int row = first_; row <= last_; ++row) memset(samples_[row], 0, sizeof samples_[row]);
    first_ = high * samples;
    last_ = to_ = -1;
    from_ = wide * samples;
}

void Sheet::spans(const int* x, const int* y, int n, int row, int bottom) {
    float crossing[most_crossings];
    int m = 0;
    for (int i = 0; i < n; ++i) {
        const int j = i + 1 < n ? i + 1 : 0, upper = y[i] < y[j] ? i : j, down = upper == i ? j : i;
        if (y[upper] == y[down]) {
            if (y[upper] == row) span(row, x[i] < x[j] ? x[i] : x[j], x[i] < x[j] ? x[j] : x[i]);
            continue;
        }
        if (row < y[upper] || row > y[down] || (row == y[down] && row < bottom) || m == most_crossings) continue;
        const float here = x[upper] + float(x[down] - x[upper]) * (row - y[upper]) / (y[down] - y[upper]);
        int k = m++;
        for (; k && crossing[k - 1] > here; --k) crossing[k] = crossing[k - 1];
        crossing[k] = here;
    }
    for (int i = 0; i + 1 < m; i += 2)
        span(row, int(ceilf(crossing[i] - 0.5f)), int(floorf(crossing[i + 1] + 0.5f)));
}

void Sheet::disc(const Point& p, float radius) {
    const float r = radius * samples;
    for (int j = -int(r); j <= int(r); ++j) {
        const float half = sqrtf(r * r - j * j);
        span(int(p.y * samples) + j, int(p.x * samples - half + 0.5f), int(p.x * samples + half));
    }
}

void Sheet::span(int row, int from, int a) {
    if (row < 0 || row >= high * samples || a < 0 || from >= wide * samples || a < from) return;
    if (from < 0) from = 0;
    if (a >= wide * samples) a = wide * samples - 1;
    if (row < first_) first_ = row;
    if (row > last_) last_ = row;
    if (from < from_) from_ = from;
    if (a > to_) to_ = a;
    unsigned* p = samples_[row];
    const unsigned head = 0xffffffffu << (from & 31), tail = 0xffffffffu >> (31 - (a & 31));
    if (from >> 5 == a >> 5) {
        p[from >> 5] |= head & tail;
        return;
    }
    p[from >> 5] |= head;
    for (int i = (from >> 5) + 1; i < a >> 5; ++i) p[i] = 0xffffffffu;
    p[a >> 5] |= tail;
}

int Sheet::covered(int x, int y) const {
    static const unsigned char ones[] = {0, 1, 1, 2, 1, 2, 2, 3};
    int sum = 0;
    const int bit = x * samples;
    for (int j = 0; j < samples; ++j) {
        const unsigned* p = samples_[y * samples + j] + (bit >> 5);
        unsigned six = p[0] >> (bit & 31);
        if ((bit & 31) > 26) six |= p[1] << (32 - (bit & 31));
        sum += ones[six & 7] + ones[six >> 3 & 7];
    }
    return sum;
}
}
