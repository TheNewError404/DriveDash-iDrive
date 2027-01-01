// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the dashboard's screen: engine, temperatures, boost, gear and ignition, with a view of the session's maxima
#ifndef APPS_MY_DASHBOARD_PAGE_DASHBOARD_HPP
#define APPS_MY_DASHBOARD_PAGE_DASHBOARD_HPP
#include "apps/my-dashboard/page/background.hpp"
#include "apps/my-dashboard/page/draw.hpp"
#include "apps/my-dashboard/page/drive_switch.hpp"
#include "apps/my-dashboard/page/further.hpp"
#include "apps/my-dashboard/page/hud_switch.hpp"
#include "apps/my-dashboard/page/probe.hpp"
#include "apps/my-dashboard/page/track_switch.hpp"
#include "apps/my-dashboard/page/view_switch.hpp"
#include "platform/hmi-page/screen.hpp"

namespace dash {
class Dashboard : public hmi::Screen {
public:
    Dashboard() : trip_(), probe_(), background_(), since_(0), blink_(false) {}

    void deliver(unsigned feed, const char* text, uint64_t now) {
        if (feed >= feed_probe) return probe_.deliver(feed, text);
        trip_.vitals.deliver(feed, text, now);
        trip_.motion.deliver(feed, text, now);
        // Chrono times with every speed, not only with the one of a tick
        const Value speed = trip_.vitals.speed();
        if (feed == feed_speed && speed.valid) further_.speed(now, speed.value);
    }

    // the knock counters and the maxima stay across visits
    void enter(unsigned state) {
        since_ = 0;
        view_.live();
        further_.enter(state);
    }
    void leave() { further_.leave(); }

    void tick(uint64_t now, unsigned* images) {
        if (!since_) {
            since_ = now;
            refresh();
        }
        blink_ = now / 200 % 2;
        trip_.advance(now, demand_shown, track_.on());
        const Readings live = current(trip_.vitals, trip_.dme);
        const Judged judged = trip_.follow(live);
        further_.follow(trip_, live);
        if (!images) return further_.show();
        Models m(images);
        draw(m, shown(live, judged));
    }
    void paint(bmw::PluginApp& page) { further_.paint(page); }
    void empty(unsigned* images) {
        Models m(images);
        empty_panel(m);
    }

    // the same without a panel, unless the engine stands or the driver has turned it off
    bool rest(uint64_t now) {
        trip_.vitals.follow(now);
        if (!background_.on() || !trip_.vitals.running(now)) return false;
        background_.work(now);
        trip_.advance(now, demand_rest, track_.on());
        const Readings live = current(trip_.vitals, trip_.dme);
        trip_.follow(live);
        further_.follow(trip_, live);
        return true;
    }
    void rest_ends() { background_.rest(); }

    void attach(hmi::Page& page) {
        background_.attach(page);
        hud_.attach(page);
        drives_.attach(page);
        track_.attach(page);
        further_.attach(page);
    }
    void close() { further_.close(); }

    // the next beat shows in the settings' boxes what holds, from the first picture on, before they are opened
    void refresh() {
        background_.refresh();
        hud_.refresh();
        drives_.refresh();
        track_.refresh();
        further_.refresh();
    }
    void boxes(bmw::PluginApp& page) {
        background_.show(page);
        hud_.show(page);
        drives_.show(page);
        track_.show(page);
        further_.boxes(page);
    }
    // the flag button, outside the page's lock
    void toggle() { view_.toggle(); }

private:
    // an alarm first, then the superknocks counted; "off" after 12 s without a value, so the reader's start, its
    // wait for another reader and its pauses do not show as off
    unsigned status() const {
        const int alarm = trip_.alarms.current(trip_.now());
        if (alarm < alarm_kinds) return status_alarm + alarm;
        const int events = trip_.knock.events();
        if (events) return status_knocked + clamp(events, 1, knock_shown) - 1;
        // counters not read lately show as unknown, never as none
        const Dme& dme = trip_.dme;
        if (dme.live()) return dme.item(dme::knock).valid ? status_clear : status_live;
        const uint64_t heard = dme.heard() > since_ ? dme.heard() : since_;
        return trip_.now() >= heard + 12000 ? status_off : status_waiting;
    }

    // an alarm brings the live values back, with the number that raised it
    Shown shown(const Readings& live, const Judged& judged) {
        Shown s;
        s.maxima = view_.maxima() && !trip_.alarms.urgent(trip_.now());
        s.red = trip_.alarms.fresh(trip_.now());
        if (s.maxima) s.judged.oil_low = trip_.records.oil_low();
        else s.judged = judged;
        s.values = s.maxima ? trip_.records.best() : live;
        s.throttle = trip_.motion.throttle();
        s.brake = trip_.motion.brake();
        s.gear = trip_.motion.gear();
        s.status = status();
        s.blink = blink_;
        s.track = track_.on();
        return s;
    }

    Trip trip_;
    Probe probe_;
    Background background_;
    HudSwitch hud_;
    DriveSwitch drives_;
    TrackSwitch track_;
    Further further_;
    uint64_t since_;  // the first tick of this visit
    bool blink_;
    ViewSwitch view_;
};
}
#endif
