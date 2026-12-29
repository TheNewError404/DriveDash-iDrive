// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// an app's place in iDrive: knows which of its pages is shown, and does everything else on one beat
#ifndef PLATFORM_HMI_PAGE_PAGE_HPP
#define PLATFORM_HMI_PAGE_PAGE_HPP
#include "platform/hmi-page/beat.hpp"
#include "platform/hmi-page/car_data.hpp"
#include "platform/hmi-page/helper.hpp"
#include "platform/hmi-page/notice.hpp"
#include "platform/hmi-page/trial.hpp"

namespace hmi {
class Page : public bmw::PluginApp, private Beat::Work {
public:
    Page(bmw::IDispatcher&, const char* name, const bmw::Bundle&, const bmw::Bundle&, const Layout&, Screen&);
    bool begin();
    // iDrive ends; the object stays, because iDrive can still hold messages for it
    void end();
    // from any thread: the next beat comes at once
    void soon() { beat_.soon(); }

private:
    // which page iDrive shows, 0 for none; visit counts, so that leaving and coming back is noticed
    struct Shown {
        unsigned state, visit;
    };
    struct Turn {
        Page* page;
        unsigned state;
    };
    enum Drawing { live, clearing, given_up };
    enum { most_faults = 3 };  // in the life of the page

    static bool turned(void* turn, const bmw::Parcel& shown);
    unsigned beat();
    Shown wanted();
    void enter(const Shown& next);
    void leave();
    void draw(uint64_t now);
    bool show(const unsigned* images);
    void refused();
    bool rest(uint64_t now);

    const Layout& layout_;
    Screen& screen_;
    pthread_mutex_t lock_;  // for wanted_, closing_ and all that the screen and the car data keep
    Beat beat_;
    Trial trial_;
    Notice notice_;
    CarData data_;
    Helper helper_;
    Turn turns_[most_states];
    Shown wanted_, on_;
    const uint64_t created_;
    uint64_t entered_, drew_;  // the visit's beginning, and its last tick
    unsigned images_[most_images];  // what iDrive has; 0 when that is unknown
    unsigned tries_, faults_;
    Drawing drawing_;
    bool closing_, drawn_, resting_;
};

// what iDrive looks for in the library
struct Descriptor {
    unsigned short major, minor;
    const char *name, *vendor;
    bmw::PluginApp* (*create)(bmw::IDispatcher&, const char*, const bmw::Bundle&, const bmw::Bundle&);
    void (*destroy)(bmw::PluginApp*);
};
}
#endif
