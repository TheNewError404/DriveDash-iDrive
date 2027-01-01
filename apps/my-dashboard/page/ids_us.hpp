// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the part of page/ids.hpp that belongs to mph, degrees Fahrenheit and psi
#ifndef APPS_MY_DASHBOARD_PAGE_IDS_US_HPP
#define APPS_MY_DASHBOARD_PAGE_IDS_US_HPP

namespace dash {
enum { img_tens_cold = 55320, img_tens_warn = 55341, img_tens_hot = 55370, img_point_white = 55413,
       img_point_hot = 55444, img_rail_target = 56530, img_wide = 56610 };
// how far each colour goes: here no number needs amber or red tens beyond the low ones
enum { cold_low = 15, warn_low = 28, warn_high = 100, hot_low = 42, hot_high = 100 };
enum { rail_steps = 72 };  // the rail target in steps of 50 psi
// the last two digits of a number in tens, as one image: ten in white, in amber and in red, a minus, nothing, and 0
enum { wide_warn = 10, wide_hot = 20, wide_minus = 30, wide_blank = 31, wide_zero = 32 };
}
#endif
