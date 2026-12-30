// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the driver's choice of the track mode, in which the alarms' values come more often at full load: a box on the
// settings page, and a file that is there while it is ticked
#ifndef APPS_MY_DASHBOARD_PAGE_TRACK_SWITCH_HPP
#define APPS_MY_DASHBOARD_PAGE_TRACK_SWITCH_HPP
#include "apps/my-dashboard/event_files.h"
#include "platform/hmi-page/page.hpp"

namespace dash {
class TrackSwitch {
public:
    TrackSwitch() : page_(0), stale_(false), on_(hmi::there(TRACK_ON)) {}

    bool on() const { return on_; }

    void attach(hmi::Page& page) {
        page_ = &page;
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

private:
    enum { action = 129, model = 130 };  // in page/template.xml

    static bool flip(void* object, const bmw::Parcel&) {
        TrackSwitch& s = *static_cast<TrackSwitch*>(object);
        const bool on = !s.on_;
        if (on) hmi::put_mark(TRACK_ON);
        else hmi::drop_mark(TRACK_ON);
        s.on_ = on;
        hmi::note(on ? "track mode chosen" : "track mode off");
        s.refresh();
        s.page_->soon();
        return true;
    }

    hmi::Page* page_;
    volatile bool stale_, on_;  // the page reads them on another thread
};
}
#endif
