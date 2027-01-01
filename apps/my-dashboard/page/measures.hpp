// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// how the dashboard writes what is measured: the values inside stay metric, and so do the alarms and the files
#ifndef APPS_MY_DASHBOARD_PAGE_MEASURES_HPP
#define APPS_MY_DASHBOARD_PAGE_MEASURES_HPP
#ifdef DASH_US
#include "apps/my-dashboard/page/measures_us.hpp"
#else
#include "apps/my-dashboard/page/measures_metric.hpp"
#endif
#endif
