// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// how a strange moment reads in the event register: a title, then a table with a row for every half second
#ifndef APPS_MY_DASHBOARD_PAGE_EVENT_TEXT_HPP
#define APPS_MY_DASHBOARD_PAGE_EVENT_TEXT_HPP
#include "apps/my-dashboard/event_files.h"
#include "apps/my-dashboard/page/motion.hpp"
#include "apps/my-dashboard/page/records.hpp"
#include <stdarg.h>
#include <time.h>

namespace dash {
// what starts an entry: the alarms and the reminder by their own numbers, then what else turns amber or red
enum Cause { cause_turbo = alarm_kinds, cause_fuel_pump, cause_retard, cause_oil, cause_coolant, cause_gearbox,
             cause_intake, cause_downpipe, causes };

inline const char* cause_name(int cause) {
    static const char* const names[causes] = {
        "OIL PRESSURE", "SUPER KNOCK", "LEAN MIXTURE", "FUEL PRESSURE", "COLD ENGINE", "BOOST BELOW TARGET",
        "FUEL RAIL UNDER 40 BAR", "IGNITION RETARD", "HOT OIL", "HOT COOLANT", "HOT GEARBOX", "HOT INTAKE AIR",
        "HOT EXHAUST"};
    return names[cause];
}

// what the panel knew at one time, and a bit for each cause that began then
struct Moment {
    uint64_t ms;
    unsigned began, gear;
    Readings values;
    Value throttle, brake, lateral, longitudinal, knocks;
    Moment() : ms(0), began(0), gear(gear_none) {}
    Moment(uint64_t now, const Readings& r, const Motion& car, const Value& events)
        : ms(now), began(0), gear(car.gear()), values(r), throttle(car.throttle()), brake(car.brake()),
          lateral(car.lateral()), longitudinal(car.longitudinal()), knocks(events) {}
};

class EventText {
public:
    EventText() { clear(); }
    void clear() { data_[used_ = column_ = 0] = 0; }
    const char* data() const { return data_; }
    unsigned size() const { return used_; }

    void title(time_t wall, unsigned began) {
        struct tm now;
        char date[32];
        const bool set = localtime_r(&wall, &now) && now.tm_year > 120 &&
                         strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", &now);
        add("\n%s ", set ? date : "clock not set");
        names(began);
        for (unsigned i = 0; i < columns; ++i) add("%s", heading(i));
        add("\n");
    }

    // seconds count from the moment the entry began
    void row(const Moment& m, uint64_t zero) {
        const Readings& v = m.values;
        column_ = 0;
        cell(Value(int(int64_t(m.ms - zero) / 100)), 1);
        cell(v.speed);
        cell(v.rpm);
        add("%*c", width(), "-NRP12345678"[m.gear < 12 ? m.gear : 0]);
        cell(m.throttle);
        cell(m.brake);
        cell(v.torque);
        cell(hundredth(v.boost), 2);
        cell(hundredth(v.boost_target), 2);
        cell(v.wastegate);
        cell(v.afr, 1);
        cell(v.afr_target, 1);
        cell(v.rail);
        cell(v.rail_target);
        cell(hundredth(v.oil_pressure), 2);
        cell(v.oil);
        cell(v.coolant);
        cell(v.gearbox);
        cell(v.iat);
        cell(v.exhaust);
        cell(v.advance, 1);
        for (int i = 0; i < Readings::cylinders; ++i) cell(v.retard[i], 1);
        cell(v.ron);
        cell(v.volts, 1);
        cell(m.knocks);
        cell(hundredth(m.lateral), 2), cell(hundredth(m.longitudinal), 2);
        cell(v.slope, 1);
        if (m.began) add("  <");
        names(m.began);
    }

private:
    enum { columns = 33 };

    // a heading is as wide as its column
    static const char* heading(unsigned i) {
        static const char* const headings[columns] = {
            "     s", "  km/h", "   rpm", " gear", "  gas%", " brake", "   Nm", "  boost", " target", "  wg%",
            "   afr", " target", "  rail", " target", "  oil_p", "  oil_t", "  coolant", "  atf", "  iat", "  egt",
            " timing", " corr1", " corr2", " corr3", " corr4", " corr5", " corr6", "  ron", " volts", " knocks",
            " g_side", " g_long", " slope%"};
        return headings[i];
    }

    int width() { return int(strlen(heading(column_++ % columns))); }

    // thousandths to hundredths
    static Value hundredth(const Value& v) { return v.valid ? Value((v.value + (v.value < 0 ? -5 : 5)) / 10) : v; }

    void cell(const Value& v, int decimals = 0) {
        char number[16] = "-";
        const int unit = decimals == 2 ? 100 : 10, size = abs(v.value);
        if (v.valid && !decimals) snprintf(number, sizeof number, "%d", v.value);
        if (v.valid && decimals)
            snprintf(number, sizeof number, "%s%d.%0*d", v.value < 0 ? "-" : "", size / unit, decimals, size % unit);
        add("%*s", width(), number);
    }

    void names(unsigned began) {
        for (int i = 0; i < causes; ++i) if (began & (1u << i)) add(" %s", cause_name(i));
        add("\n");
    }

    // what does not fit is left out
    void add(const char* format, ...) __attribute__((format(printf, 2, 3))) {
        va_list list;
        va_start(list, format);
        const int more = vsnprintf(data_ + used_, sizeof data_ - used_, format, list);
        va_end(list);
        if (more > 0 && used_ + more < sizeof data_) used_ += more;
        data_[used_] = 0;
    }

    char data_[event_bytes];
    unsigned used_, column_;
};
}
#endif
