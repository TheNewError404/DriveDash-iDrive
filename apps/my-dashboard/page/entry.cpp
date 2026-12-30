// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what iDrive loads: makes the page with the dashboard in it and connects the buttons
#include "apps/my-dashboard/page/dashboard.hpp"
#include "apps/my-dashboard/ram_files.h"
#include "platform/hmi-page/page.hpp"
#include <new>

const hmi::Files hmi::files = {
    DASH_HOME "/armed", DASH_HOME "/attempt", DASH_HOME "/disabled", DASH_HOME "/proven", DASH_HOME "/displayed",
    RAM_LOADED, DASH_HOME "/libMyDashboard.so", RAM_PAGE_LOG, RAM_EARLY_LOG, RAM_READER_LOG,
    {"/fs/usb0/drivedash-off.txt", "/fs/usb1/drivedash-off.txt"}
};

namespace {
const unsigned states[] = {dash::dash_state, dash::chrono_state, 0};
const hmi::Layout layout = {
    states, dash::feeds, dash::feeds_end, dash::model_first, dash::Models::count, 100, DASH_HOME "/nbt_dash"
};

struct DriveDash {
    DriveDash(bmw::IDispatcher& dispatcher, const char* name, const bmw::Bundle& parameters,
              const bmw::Bundle& settings)
        : page(dispatcher, name, parameters, settings, layout, screen) {}

    dash::Dashboard screen;
    hmi::Page page;
};
DriveDash* made;

bool flag(void* object, const bmw::Parcel&) {
    static_cast<DriveDash*>(object)->screen.toggle();
    return true;
}

bool settings_turned(void* object, const bmw::Parcel&) {
    DriveDash& all = *static_cast<DriveDash*>(object);
    all.screen.refresh();
    all.page.soon();
    return true;
}

bmw::PluginApp* create(bmw::IDispatcher& dispatcher, const char* name, const bmw::Bundle& parameters,
                       const bmw::Bundle& settings) {
    // Chrono's pictures first: when they were to blame, the page itself may start
    dash::PictureTrial::settle();
    if (made || !hmi::Trial::may_start()) return 0;
    // without memory for it, new would end iDrive's program
    void* const room = malloc(sizeof(DriveDash));
    if (!room) return 0;
    made = new (room) DriveDash(dispatcher, name, parameters, settings);
    const bmw::Handler view = {made, flag}, boxes = {made, settings_turned};
    made->page.addHandler(dash::view_action, view);
    made->page.addHandler(dash::settings_state, 1, boxes);
    made->screen.attach(made->page);
    if (!made->page.begin()) {
        hmi::note("iDrive did not take the page");
        return 0;
    }
    dash::HudSwitch::start();
    return &made->page;
}

void destroy(bmw::PluginApp*) {
    if (!made) return;
    made->page.end();
    made->screen.close();
}
}

extern "C" {
__attribute__((visibility("default"))) hmi::Descriptor pluginAppInfo = {
    1, 1, "MyDashboard", "NBT-Project", create, destroy
};
}
