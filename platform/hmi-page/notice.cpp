// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the numbers are those of the message in panel/page_xml.py
#include "platform/hmi-page/notice.hpp"
#include <stdio.h>

namespace hmi {
namespace {
enum { line_model = 6, title_model = 9, button_model = 14, state = 11, event = 12, button = 13 };
enum { open_ms = 5000, trial_ms = 125000, read_ms = 10000 };
}

Notice::Notice(bmw::PluginApp& page, Beat& beat, bool wanted, uint64_t now)
    : page_(page), beat_(beat), opens_(now + open_ms), ends_(now + trial_ms), closes_(0), wanted_(wanted),
      opened_(false), shown_(false) {
    const bmw::Handler turn = {this, turned}, press = {this, pressed};
    page_.addHandler(state, 1, turn);
    page_.addHandler(button, press);
}

unsigned Notice::beat(uint64_t now) {
    if (!wanted_) return 0;
    if (!opened_) {
        if (now < opens_) return unsigned(opens_ - now);
        opened_ = true;
        page_.updateModel(button_model, "OK");
        write(now);
        page_.triggerEvent(event);
    } else if (shown_) {
        write(now);
        if (closes_ && now >= closes_) close();
    }
    // iDrive can hold it back behind its welcome picture; its turn then wakes the beat
    return shown_ || now < ends_ ? 1000 : 0;
}

void Notice::write(uint64_t now) {
    if (now < ends_) {
        char left[48];
        const unsigned seconds = unsigned((ends_ - now + 999) / 1000);
        snprintf(left, sizeof left, "First start of DriveDash: %u:%02u to go", seconds / 60, seconds % 60);
        page_.updateModel(title_model, "Please wait");
        page_.updateModel(line_model, left);
        page_.updateModel(line_model + 1, "Leave the ignition on");
        page_.updateModel(line_model + 2, "and do not lock the car.");
        return;
    }
    if (closes_) return;
    closes_ = now + read_ms;
    page_.updateModel(title_model, "DriveDash");
    page_.updateModel(line_model, "The first start went well.");
    page_.updateModel(line_model + 1, "You can use the car as usual.");
    page_.updateModel(line_model + 2, "");
}

void Notice::close() {
    if (!shown_) return;
    shown_ = false;
    page_.triggerEvent(event, bmw::Parcel(false));
}

bool Notice::turned(void* object, const bmw::Parcel& parcel) {
    Notice& notice = *static_cast<Notice*>(object);
    bool shown = false;
    if (!parcel.readBool(shown)) return false;
    notice.shown_ = shown;
    if (shown) notice.beat_.soon();
    return true;
}

bool Notice::pressed(void* notice, const bmw::Parcel&) {
    static_cast<Notice*>(notice)->close();
    return true;
}
}
