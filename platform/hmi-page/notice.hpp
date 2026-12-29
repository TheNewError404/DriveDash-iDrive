// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the message of a new installation: it asks the driver to leave the ignition on for the first two minutes
#ifndef PLATFORM_HMI_PAGE_NOTICE_HPP
#define PLATFORM_HMI_PAGE_NOTICE_HPP
#include "platform/hmi-page/beat.hpp"

namespace hmi {
class Notice {
public:
    // wanted is false when the installation has proved itself earlier
    Notice(bmw::PluginApp& page, Beat& beat, bool wanted, uint64_t now);
    // the milliseconds until it needs the next beat, 0 when it needs none
    unsigned beat(uint64_t now);

private:
    static bool turned(void* notice, const bmw::Parcel& shown);
    static bool pressed(void* notice, const bmw::Parcel&);
    void write(uint64_t now);
    void close();

    bmw::PluginApp& page_;
    Beat& beat_;
    uint64_t opens_, ends_, closes_;
    bool wanted_, opened_;
    volatile bool shown_;  // set on iDrive's threads
};
}
#endif
