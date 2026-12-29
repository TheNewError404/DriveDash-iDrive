// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// packs a part of the page as a PNG with alpha: runs of the pixel before or above, in the fixed codes of deflate
#ifndef APPS_MY_DASHBOARD_CHRONO_PNG_HPP
#define APPS_MY_DASHBOARD_CHRONO_PNG_HPP
#include "apps/my-dashboard/chrono/canvas.hpp"
#include "apps/my-dashboard/chrono/deflate.hpp"

namespace chrono {
class Packer : private Deflate {
public:
    Packer() {
        for (unsigned i = 0; i < 256; ++i) whole_[i] = i ? (255 * 65536 + i / 2) / i : 0;
    }

    // the bytes written, 0 when room is too small
    unsigned pack(Canvas& canvas, unsigned char* out, unsigned room) {
        static const unsigned char start[] = {137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R'};
        const unsigned width = canvas.width();
        if (room < 256 || width > part_width || width <= 256) return 0;
        out_ = out;
        end_ = room - 64;
        memcpy(out, start, sizeof start);
        number(16, width);
        number(20, page_height);
        memcpy(out + 24, "\10\6\0\0", 5);
        number(29, crc(12, 29));
        memcpy(out + 37, "IDAT\x78\x01", 6);
        used_ = 43;
        held_ = waiting_ = 0;
        bits(3, 3);  // the only block, with fixed codes
        const unsigned sum = rows(canvas, width);
        symbol(256);
        bits(0, 7);
        if (used_ >= end_) return 0;
        number(used_, sum);
        used_ += 4;
        number(33, used_ - 41);
        number(used_, crc(37, used_));
        memcpy(out + used_ + 4, "\0\0\0\0IEND\xae\x42\x60\x82", 12);
        return used_ + 16;
    }

private:
    // alpha in 52 steps and faint colours in rougher ones, which nobody sees and which pack better
    unsigned settle(unsigned p) const {
        const unsigned alpha = p >> 24;
        const unsigned level = (alpha + 2) / 5 * 5;
        if (!level) return 0;
        const unsigned rough = alpha < 48 ? 15 : alpha < 128 ? 7 : 1;
        unsigned out = level << 24;
        for (int shift = 0; shift < 24; shift += 8) {
            unsigned c = ((p >> shift & 255) * whole_[alpha] + 32768) >> 16;
            c = (c + rough / 2) & ~rough;
            out |= (c > 255 ? 255 : c) << (16 - shift);
        }
        return out;
    }

    // the image's checksum is taken along the way
    unsigned rows(Canvas& canvas, unsigned width) {
        unsigned low = 1, high = 0, raw = 0, last = 0;
        memset(seen_, 0, sizeof seen_);
        for (int y = 0; y < page_height; ++y) {
            unsigned* now = lines_[y % kept];
            const unsigned* from = canvas.row(y);
            symbol(0);
            high += low;
            for (unsigned x = 0; x < width; ++x) {
                if (from[x] != raw) last = settle(raw = from[x]);
                now[x] = last;
                if (!last) {
                    high += 4 * low;
                    continue;
                }
                for (unsigned rest = last; rest; rest >>= 8) high += low += rest & 255;
                for (unsigned rest = last; !(rest >> 24); rest = rest << 8 | 255) high += low;
            }
            low %= 65521;
            high %= 65521;
            row(now, y, width);
        }
        return high << 16 | low;
    }

    static unsigned run(const unsigned* a, const unsigned* b, unsigned most) {
        unsigned n = 0;
        while (n < most && a[n] == b[n]) ++n;
        return n;
    }

    // each time the longest of the pixel before, the row above and the last place with these two pixels
    void row(const unsigned* now, int y, unsigned width) {
        const unsigned stride = 4 * width + 1;
        for (unsigned x = 0; x < width;) {
            const unsigned most = width - x < 64 ? width - x : 64;
            unsigned length = x ? run(now + x, now + x - 1, most) : 0, back = 4;
            if (length < most && y) {
                const unsigned up = run(now + x, lines_[(y - 1) % kept] + x, most);
                if (up > length + 1 || (up && !length)) length = up, back = stride;
            }
            if (length < 8 && x + 1 < width) {
                unsigned& place = seen_[(now[x] * 2654435761u ^ now[x + 1] * 40503u) >> 20 & (places_kept - 1)];
                const unsigned here = y * page_width + x + 1, then = place;
                place = here;
                const int row = int((then - 1) / page_width);
                const unsigned column = (then - 1) % page_width;
                if (then && y - row < kept && (row < y || column < x)) {
                    const unsigned limit = width - column < most ? width - column : most;
                    const unsigned far = run(now + x, lines_[row % kept] + column, limit);
                    if (far > length + 1) length = far, back = (y - row) * stride + 4 * x - 4 * column;
                }
            }
            if (length) {
                copy(4 * length, back);
                x += length;
                continue;
            }
            for (int shift = 0; shift < 32; shift += 8) symbol(now[x] >> shift & 255);
            ++x;
        }
    }

    enum { kept = 16, places_kept = 4096 };    unsigned whole_[256], lines_[kept][part_width], seen_[places_kept];
};
}
#endif
