// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the driver's choice to have no drives recorded: a box on the settings page, and a file that nbt_dash looks for
#ifndef APPS_MY_DASHBOARD_PAGE_DRIVE_SWITCH_HPP
#define APPS_MY_DASHBOARD_PAGE_DRIVE_SWITCH_HPP
#include "apps/my-dashboard/event_files.h"
#include "platform/hmi-page/page.hpp"

namespace dash {
class DriveSwitch {
public:
    DriveSwitch() : page_(0), stale_(false) {}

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
        page.updateModel(model, !hmi::there(DRIVES_OFF));
    }

private:
    enum { action = 98, model = 99 };  // in page/template.xml

    static bool flip(void* object, const bmw::Parcel&) {
        DriveSwitch& s = *static_cast<DriveSwitch*>(object);
        const bool wanted = hmi::there(DRIVES_OFF);
        if (wanted) hmi::drop_mark(DRIVES_OFF);
        else hmi::put_mark(DRIVES_OFF);
        hmi::note(wanted ? "drives recorded" : "drives not recorded");
        s.refresh();
        s.page_->soon();
        return true;
    }

    hmi::Page* page_;
    volatile bool stale_;
};
}
#endif
