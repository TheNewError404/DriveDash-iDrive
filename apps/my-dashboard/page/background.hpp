// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the driver's choice to read while another page is shown: a box on a settings page behind the OPTION button
#ifndef APPS_MY_DASHBOARD_PAGE_BACKGROUND_HPP
#define APPS_MY_DASHBOARD_PAGE_BACKGROUND_HPP
#include "apps/my-dashboard/page/picture_trial.hpp"
#include "platform/hmi-page/page.hpp"

namespace dash {
class Background {
public:
    Background() : page_(0), since_(0), stale_(false), proven_(newer(BACKGROUND_PROVEN, hmi::files.library)),
                   on_(!hmi::there(BACKGROUND_OFF) &&
                       (proven_ || !newer(BACKGROUND_TRIAL, hmi::files.library))) {}

    bool on() const { return on_; }

    void attach(hmi::Page& page) {
        page_ = &page;
        if (!on_) hmi::note(hmi::there(BACKGROUND_OFF) ? "background reading not wanted"
                                                                      : "background trial was cut short, reading off");
        const bmw::Handler box = {this, flip};
        page.addHandler(action, box);
    }

    // the box in the settings: marked on any thread, changed on the beat
    void refresh() { stale_ = true; }
    void show(bmw::PluginApp& page) {
        if (!stale_) return;
        stale_ = false;
        page.updateModel(model, bool(on_));
    }

    // a tick at work; the first minutes after an installation are a trial, and should the head unit go down in them the
    // box is empty until the driver ticks it or the next installation tries again
    void work(uint64_t now) {
        if (proven_) return;
        if (!since_) {
            since_ = now;
            if (!hmi::put_mark(BACKGROUND_TRIAL)) on_ = false;
        }
        if (now - since_ < trial_ms) return;
        proven_ = hmi::put_mark(BACKGROUND_PROVEN);
        hmi::note(proven_ ? "background reading proven" : "background proof failed");
        rest();
    }

    // no more ticks for now
    void rest() {
        if (since_) hmi::drop_mark(BACKGROUND_TRIAL);
        since_ = 0;
    }

private:
    enum { action = 23, model = 24 };  // in page/template.xml
    enum { trial_ms = 120000 };

    // the choice outlives a restart as a file that is there while the box is empty
    static bool flip(void* object, const bmw::Parcel&) {
        Background& b = *static_cast<Background*>(object);
        const bool on = !b.on_;
        if (on) hmi::drop_mark(BACKGROUND_OFF);
        else hmi::put_mark(BACKGROUND_OFF);
        hmi::drop_mark(BACKGROUND_TRIAL);
        b.on_ = on;
        hmi::note(on ? "background reading chosen" : "background reading not wanted");
        b.refresh();
        b.page_->soon();
        return true;
    }

    hmi::Page* page_;
    uint64_t since_;  // when the trial began, 0 without one
    volatile bool stale_;
    bool proven_;
    volatile bool on_;  // the page reads it on another thread
};
}
#endif
