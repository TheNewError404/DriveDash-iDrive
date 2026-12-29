// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Chrono, the page behind the button under the flag: times pulls and brakings on every page, and shows them here
#ifndef APPS_MY_DASHBOARD_PAGE_STOPWATCH_HPP
#define APPS_MY_DASHBOARD_PAGE_STOPWATCH_HPP
#include "apps/my-dashboard/chrono/chrono.hpp"
#include "apps/my-dashboard/page/pictures.hpp"
#include "apps/my-dashboard/page/run_notes.hpp"
#include "apps/my-dashboard/page/trip.hpp"
#include "platform/hmi-page/page.hpp"

namespace dash {
class Stopwatch {
public:
    explicit Stopwatch(Pictures& pictures)
        : pictures_(pictures), page_(0), title_(0), best_(false), box_(false), stale_(false), cleared_(false) {}

    void attach(hmi::Page& page) {
        page_ = &page;
        if (!chrono::load_book(watch_.book, text_)) hmi::note("chrono: runs could not be read");
        if (pictures_.off()) hmi::note("chrono: off");
        const bmw::Handler flag = {this, flip}, box = {this, tick};
        page.addHandler(chrono_best_action, flag);
        page.addHandler(chrono_clear_action, box);
    }

    // under the page's lock, on whatever page
    void speed(uint64_t ms, int kmh) { watch_.speed(unsigned(ms), kmh); }
    void follow(const Trip& trip, const Readings& live) {
        moment_ = watch_.complete(moment(trip, live));
        board_.track(moment_);
        const chrono::Mode before = watch_.live();
        watch_.tick(moment_);
        notes_.follow(watch_, moment_, before);
        clearing();
        // a run that is going on is written once it has ended
        if (!watch_.changed() || watch_.live() != chrono::idle) return;
        watch_.saved();
        pictures_.save(watch_.book);
    }

    // under the lock, with Chrono on the screen
    void enter() {
        best_ = false;
        pictures_.enter(chrono_picture, chrono_notice);
    }
    void show() {
        if (pictures_.off()) return;
        chrono::View view;
        board_.fill(view, watch_, moment_, best_);
        pictures_.show(view);
    }

    // without the lock
    void paint(bmw::PluginApp& page) {
        const int title = best_ ? text_best : text_chrono;
        if (title != title_ && page.updateModel(chrono_title, bmw::TextID(title))) title_ = title;
    }

    // the box in the settings: marked on any thread, changed on the beat
    void refresh() { stale_ = true; }
    void show_box(bmw::PluginApp& page) {
        if (!stale_) return;
        stale_ = false;
        page.updateModel(chrono_clear_model, bool(box_));
    }

private:
    enum { text_chrono = 5, text_best = 6 };  // the lines of build.py

    static int known(const Value& v) { return v.valid ? v.value : int(chrono::none); }
    static chrono::Moment moment(const Trip& trip, const Readings& live) {
        chrono::Moment m;
        m.ms = unsigned(trip.now());
        m.kmh = known(live.speed);
        m.gas = known(trip.motion.throttle());
        m.brake = known(trip.motion.brake());
        m.hp = known(live.power);
        m.along = known(trip.motion.longitudinal());
        m.across = known(trip.motion.lateral());
        m.slope = known(live.slope);
        return m;
    }

    // the flag button turns between the last runs and the best ones
    static bool flip(void* object, const bmw::Parcel&) {
        Stopwatch& s = *static_cast<Stopwatch*>(object);
        s.best_ = !s.best_;
        return true;
    }

    static bool tick(void* object, const bmw::Parcel&) {
        Stopwatch& s = *static_cast<Stopwatch*>(object);
        s.box_ = !s.box_;
        s.refresh();
        s.page_->soon();
        return true;
    }

    // the best runs come back when the box is emptied before a new one is made
    void clearing() {
        if (cleared_ && watch_.news()) {
            cleared_ = false;
            box_ = false;
        }
        const bool wanted = box_;
        if (wanted == cleared_) return;
        cleared_ = wanted;
        if (wanted) {
            kept_ = watch_.book;
            watch_.book.forget_best();
        } else {
            watch_.book = kept_;
        }
        pictures_.save(watch_.book);
        hmi::note(wanted ? "chrono: best runs cleared" : "chrono: best runs back");
    }

    chrono::Watch watch_;
    chrono::Board board_;
    chrono::Moment moment_;
    chrono::Book kept_;
    Pictures& pictures_;
    RunNotes notes_;
    hmi::Page* page_;
    int title_;                 // the one on the page, 0 while that is unknown
    volatile bool best_, box_, stale_;  // set by the buttons on another thread
    bool cleared_;
    char text_[chrono::Book::text_bytes];
};
}
#endif