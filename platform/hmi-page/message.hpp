// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one number out of a message of the car's data, which looks like {"gear":7} or {"temperature":{"oil":90,"engine":88}}
#ifndef PLATFORM_HMI_PAGE_MESSAGE_HPP
#define PLATFORM_HMI_PAGE_MESSAGE_HPP
#include <string.h>

namespace hmi {
inline const char* past_blanks(const char* p) { return p + strspn(p, " \t\r\n"); }

// the end of a text in quotes, from its first quote on; at the closing one, or at the end of the message
inline const char* closing_quote(const char* p) {
    for (++p; *p && *p != '"'; ++p) if (*p == '\\' && p[1]) ++p;
    return p;
}

// where the value of a key begins in the object that starts at p, only in that object itself; 0 without one
inline const char* value_of(const char* p, const char* key) {
    p = past_blanks(p);
    if (*p != '{') return 0;
    int depth = 0;
    for (; *p; ++p) {
        if (*p == '{' || *p == '[') ++depth;
        if ((*p == '}' || *p == ']') && !--depth) return 0;
        if (*p != '"') continue;
        const char* const name = p + 1;
        p = closing_quote(p);
        if (!*p) return 0;
        const char* const colon = past_blanks(p + 1);
        const size_t size = p - name;
        const bool same = depth == 1 && size == strlen(key) && !memcmp(name, key, size);
        if (same && *colon == ':') return past_blanks(colon + 1);
    }
    return 0;
}

inline bool digit(char c) { return c >= '0' && c <= '9'; }

// in thousandths, cut after the third decimal; member is for a value inside another object, 0 without one
// false for null, for anything but a plain number and for one above two million
inline bool number_in(const char* text, const char* key, const char* member, int& thousandths) {
    const char* p = text ? value_of(text, key) : 0;
    if (p && member) p = value_of(p, member);
    if (!p) return false;
    const bool negative = *p == '-';
    if (negative) ++p;
    if (!digit(*p)) return false;
    int whole = 0, part = 0;
    for (; digit(*p); ++p) {
        whole = whole * 10 + (*p - '0');
        if (whole > 2000000) return false;
    }
    if (*p == '.')
        for (int unit = 100; digit(*++p); unit /= 10) part += (*p - '0') * unit;
    p = past_blanks(p);
    if (*p != ',' && *p != '}') return false;
    thousandths = (whole * 1000 + part) * (negative ? -1 : 1);
    return true;
}
}
#endif
