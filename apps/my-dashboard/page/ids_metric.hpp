// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the part of page/ids.hpp that belongs to km/h, degrees Celsius and bar
#ifndef APPS_MY_DASHBOARD_PAGE_IDS_METRIC_HPP
#define APPS_MY_DASHBOARD_PAGE_IDS_METRIC_HPP

namespace dash {
enum { img_tens_cold = 55320, img_tens_warn = 55340, img_tens_hot = 55370, img_point_white = 55410,
       img_point_hot = 55441, img_rail_target = 55620 };
// how far each colour goes: from 0 up to its low, then amber and red from their high on
enum { cold_low = 7, warn_low = 15, warn_high = 85, hot_low = 29, hot_high = 95 };
enum { rail_steps = 50 };  // the rail target in steps of 5 bar
}
#endif
