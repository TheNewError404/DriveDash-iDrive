// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// starts the head-up display program with the car, and the driver's choice to go without: a box on the settings page
#ifndef APPS_MY_DASHBOARD_PAGE_HUD_SWITCH_HPP
#define APPS_MY_DASHBOARD_PAGE_HUD_SWITCH_HPP
#include "apps/my-dashboard/event_files.h"
#include "platform/hmi-page/helper.hpp"
#include "platform/hmi-page/page.hpp"

namespace dash {
class HudSwitch {
public:
    HudSwitch() : page_(0), stale_(false) {}

    void attach(hmi::Page& page) {
        page_ = &page;
        const bmw::Handler box = {this, flip};
        page.addHandler(action, box);
    }

    // /fs/ram3 may not be mounted yet, so the program keeps its own diary on the disk
    static void start() {
        if (!on() || !hmi::there(HUD_PROGRAM)) return;
        const bool started = hmi::launch(HUD_PROGRAM, "/dev/null") > 0;
        hmi::note(started ? "head-up display started" : "head-up display unavailable");
    }

    // the box in the settings: marked on any thread, changed on the beat
    void refresh() { stale_ = true; }
    void show(bmw::PluginApp& page) {
        if (!stale_) return;
        stale_ = false;
        page.updateModel(model, on());
    }

private:
    enum { action = 66, model = 67 };  // in page/template.xml

    // the program takes HUD_ON away after a fault or on a car with another display: the box is empty then
    static bool on() { return hmi::there(HUD_ON) && !hmi::there(HUD_OFF); }

    // a running program sees its files change and ends by itself
    static bool flip(void* object, const bmw::Parcel&) {
        HudSwitch& s = *static_cast<HudSwitch*>(object);
        if (on()) {
            hmi::put_mark(HUD_OFF);
            hmi::note("head-up display not wanted");
        } else {
            hmi::drop_mark(HUD_OFF);
            hmi::put_mark(HUD_ON);
            hmi::note("head-up display chosen");
            start();
        }
        s.refresh();
        s.page_->soon();
        return true;
    }

    hmi::Page* page_;
    volatile bool stale_;
};
}
#endif
