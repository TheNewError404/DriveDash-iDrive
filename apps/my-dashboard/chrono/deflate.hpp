// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// writes bytes, numbers and the fixed codes of deflate into a buffer
#ifndef APPS_MY_DASHBOARD_CHRONO_DEFLATE_HPP
#define APPS_MY_DASHBOARD_CHRONO_DEFLATE_HPP

namespace chrono {
class Deflate {
protected:
    Deflate() {
        for (int i = 0; i < 288; ++i) {
            size_[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;
            const unsigned code = i < 144 ? 48 + i : i < 256 ? 400 + i - 144 : i < 280 ? i - 256 : 192 + i - 280;
            code_[i] = short(turned(code, size_[i]));
        }
        for (unsigned i = 0; i < 256; ++i) {
            unsigned c = i;
            for (int k = 0; k < 8; ++k) c = c & 1 ? 0xedb88320u ^ (c >> 1) : c >> 1;
            crc_[i] = c;
        }
    }

    static unsigned turned(unsigned code, int size) {
        unsigned out = 0;
        while (size--) {
            out = out << 1 | (code & 1);
            code >>= 1;
        }
        return out;
    }

    void number(unsigned at, unsigned n) {
        for (int i = 0; i < 4; ++i) out_[at + i] = (unsigned char)(n >> (24 - 8 * i));
    }

    unsigned crc(unsigned from, unsigned to) const {
        unsigned c = 0xffffffffu;
        for (unsigned i = from; i < to; ++i) c = crc_[(c ^ out_[i]) & 255] ^ (c >> 8);
        return ~c;
    }

    void bits(unsigned value, int count) {
        held_ |= value << waiting_;
        waiting_ += count;
        for (; waiting_ >= 8; waiting_ -= 8, held_ >>= 8)
            if (used_ < end_) out_[used_++] = (unsigned char)held_;
    }
    void symbol(int i) { bits(code_[i], size_[i]); }

    // bytes copied from so far back
    void copy(int bytes, unsigned back) {
        static const short base[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83,
                                     99, 115, 131, 163, 195, 227, 258};
        int i = 27;
        while (base[i] > bytes) --i;
        symbol(257 + i);
        if (i >= 8) bits(bytes - base[i], (i - 4) / 4);
        --back;
        int high = 1;
        while (back >> (high + 1)) ++high;
        bits(turned(2 * high + (back >> (high - 1) & 1), 5), 5);
        bits(back & ((1u << (high - 1)) - 1), high - 1);
    }

    unsigned char* out_;
    unsigned used_, end_, held_;
    int waiting_;

private:
    unsigned crc_[256];
    short code_[288];
    unsigned char size_[288];
};
}
#endif
