// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// decides: the bar comes on with the engine, gives way to others who draw, and stops when the cluster has a fault
// calls no system function: time, car data and messages come from outside, so the same logic runs on a PC
#ifndef APPS_MY_DASHBOARD_HUD_DIRECTOR_HPP
#define APPS_MY_DASHBOARD_HUD_DIRECTOR_HPP
#include "cluster.hpp"
#include "painter.hpp"

namespace hud {
struct Car {
    int revs;          // -1 when none arrive
    char gear;         // '-' when unknown
    const Step* step;  // null without a route of Maps
    bool night;        // the cluster writes in orange
};

class Output {
public:
    virtual bool send(const Order& o) = 0;
    virtual void report(const char* what, int a, int b) = 0;
    // the program of Android Auto that draws: 0 was not there, 1 was and is stopped, -1 cannot be stopped
    virtual int stop_android() = 0;
protected:
    ~Output() {}
};

class Director {
public:
    enum { running_ms = 5000, stopped_ms = 120000, no_data_ms = 5000, answer_ms = 5000, drawing_ms = 2500,
           closing_ms = 3000, pace_ms = 400, retry_ms = 300, silence_ms = 5000, piece = 438 };

    Director(Output& u, unsigned own) : u_(u), own_(own), phase_(resting), after_(resting), began_(0),
        running_since_(0), zero_since_(0), data_at_(0), deadline_(0), since_(0), next_(0), item_(0), pieces_(0),
        total_(0), sent_(0), bytes_(0), refused_(false), reborn_(false), stop_(false), awaited_(0), awaited_zone_(0),
        outcome_(none), other_size_(false), last_revs_(-1), step_(-1), gear_(0), with_road_(false), night_(false),
        in_a_row_(0), reason_(0), pictures(0), total_ms(0), longest_ms(0) {}

    bool finished() const { return phase_ == ended; }
    const char* reason() const { return reason_; }
    void stop() { stop_ = true; }
    // the bar is on and the engine runs: a restart of iDrive would be suspicious now
    bool at_risk() const { return active() && !zero_since_; }

    void hears(const Message& m);

    // one step; returns in how many milliseconds to call again
    unsigned tick(Time now, const Car& a);

private:
    enum Phase { resting, opening, ready, sending, confirming, waiting, closing, silent, ended };
    enum Outcome { none, yes, no };
    struct Item {
        unsigned function;
        unsigned char zone, value;
    };

    bool active() const { return phase_ != resting && phase_ != closing && phase_ != silent && phase_ != ended; }

    void engine(Time now, const Car& a);
    // at a traffic light the engine stops by itself: the bar stays, at zero, for two minutes
    bool running(Time now) const {
        return now < data_at_ + no_data_ms && (!zero_since_ || now < zero_since_ + stopped_ms);
    }

    unsigned rest(Time now);

    // true when it was there and is stopped; the reason is set only when it cannot be stopped
    bool android_stopped();

    // someone else draws: Android Auto is stopped, BMW's navigation gets the place; false when giving way
    bool others(Time now);

    bool order(Time now, unsigned function, unsigned zone_, int value, unsigned time);
    bool send(Time now, const Order& o);

    unsigned open(Time now);

    // in steps of 50 rpm; at idle the bar ignores small changes, as each drawing is work for the cluster
    int step_of(int revs);

    unsigned draw(Time now, const Car& a);

    unsigned send_piece(Time now);

    // each piece is confirmed first, then the end of the drawing: without waiting the pictures pile up in the cluster
    unsigned confirm(Time now);

    unsigned await_drawing(Time now);

    unsigned on_refusal(Time now);

    // with the car off the cluster is silent anyway: that is a fault only with the engine running
    unsigned on_silence(Time now);

    unsigned on_loss() { return finish("the link is lost"); }

    static const Item* closing_items(int& count);

    unsigned shut(Time, Phase after, const char* why);

    // turns off our zones, one answer at a time; when the cluster is silent the other orders go out anyway
    unsigned close_down(Time now);

    // the cluster is silent or has restarted: no order for five seconds, then clear the zones twice and end
    unsigned halt(Time now, const char* why);
    unsigned cleanup(Time now);

    unsigned finish(const char* why);

    Output& u_;
    const unsigned own_;
    Phase phase_, after_;
    Time began_, running_since_, zero_since_, data_at_, deadline_, since_, next_;
    int item_;
    unsigned pieces_;
    int total_, sent_, bytes_;
    bool refused_, reborn_, stop_;
    unsigned awaited_, awaited_zone_;
    Outcome outcome_;
    bool other_size_;
    int last_revs_, step_;
    char gear_;
    bool with_road_, night_;
    int in_a_row_;
    const char* reason_;
    Memory memory_;
    Others others_;
    Painter painter_;
    Step shown_;
    unsigned char data_[Painter::room];

public:
    int pictures, total_ms, longest_ms;
};
}
#endif
