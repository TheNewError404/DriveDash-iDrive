// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the few functions of the C library's maths that the pictures need, so that the page asks for no other library
#ifndef APPS_MY_DASHBOARD_CHRONO_MATHS_HPP
#define APPS_MY_DASHBOARD_CHRONO_MATHS_HPP

namespace chrono {
inline float root(float x) {
    __asm__("fsqrt" : "+t"(x));
    return x;
}

inline void sine(float angle, float& across, float& down) {
    __asm__("fsincos" : "=t"(across), "=u"(down) : "0"(angle));
}

inline int below(float x) {
    const int n = int(x);
    return n > x ? n - 1 : n;
}
inline int above(float x) {
    const int n = int(x);
    return n < x ? n + 1 : n;
}

inline float size_of(float x) { return x < 0 ? -x : x; }
}
#endif