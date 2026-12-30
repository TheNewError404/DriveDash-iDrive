// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what to read next: boost first, then whatever has waited longest for its turn, as many as one request may hold
#ifndef APPS_MY_DASHBOARD_READER_PLAN_HPP
#define APPS_MY_DASHBOARD_READER_PLAN_HPP
#include "apps/my-dashboard/reader/protocol.hpp"
#include "apps/my-dashboard/reader/ring.hpp"

namespace dme {
class Plan {
public:
    Plan() : limit_(group_max), cylinders_(cylinders), turn_(0), edge_(0), counter_(0), dropped_(0), answered_(0),
             angles_(0) { begin(); }

    unsigned limit() const { return limit_; }
    // what this engine does not have is never asked
    void fit(unsigned count) {
        cylinders_ = count;
        for (int i = 0; i < asked_items; ++i)
            if (!spec(Item(i)).did || (i == advance && !count)) drop(Item(i));
    }
    void drop(Item item) { dropped_ |= 1u << item; }
    // the DME knows this value
    void answered(Item item) { answered_ |= 1u << item; }
    bool known(int item) const { return answered_ >> item & 1; }

    // a request for this many identifiers was turned down: ask for fewer
    void shrink(unsigned asked) {
        limit_ = asked > 2 ? asked - 1 : 1;
        turn_ = angles_ = 0;
        begin();
    }

    // the values of a group that fails now and then wait some seconds, each longer than the one before it, so that
    // they come back in different groups; boost goes on
    void put_off(const Request& group) {
        for (unsigned i = 0; i < group.count; ++i) {
            if (group.item[i] == advance) angles_ = turn_ + wait_turns;
            else if (group.item[i] != boost) due_[group.item[i]] += wait_turns * (i + 1);
        }
    }

    // a new visit: what the DME has answered before gets another chance, and so does a group size that worked
    void renew(unsigned proven) {
        dropped_ &= ~answered_;
        if (limit_ < proven) limit_ = proven;
    }

    // the value in a group that has never been answered, -1 without one
    int stranger(const Request& group) const {
        for (unsigned i = 0; i < group.count; ++i)
            if (!known(group.item[i])) return group.item[i];
        return -1;
    }

    // boost is in every group and in every other single read; every few turns two ignition angles, which leave a
    // group of two no room for it; false once nothing is left to read
    bool next(Request& out, Pace pace) {
        out = Request();
        ++turn_;
        const bool pair = pairs(pace);
        if (!dropped(boost) && (limit_ == 1 ? turn_ % 2 : limit_ > 2 || !pair)) out.add(boost);
        if (pair) {
            out.add(advance, edge_);
            edge_ = (edge_ + 1) % cylinders_;
            out.add(advance, edge_);
        }
        while (out.count < limit_) {
            int item = earliest(out, false);
            if (item < 0) item = earliest(out, true);
            if (item < 0) break;
            take(out, Item(item), pace);
        }
        if (!out.count && !dropped(boost)) out.add(boost);
        return out.count > 0;
    }

private:
    enum { wait_turns = 20 };

    // boost and oil pressure wait for the ambient pressure, so it goes first
    void begin() {
        for (int i = 0; i < asked_items; ++i) due_[i] = i != ambient;
    }

    // turns between two reads of a value: the smaller, the more often; they share out the room that there is, so what
    // comes sooner at full load or in track mode makes others wait
    static unsigned period(int item, Pace pace) {
        static const unsigned periods[3][asked_items] = {
            {0, 12, 24, 80, 80, 160, 48, 24, 12, 16, 480, 32, 24, 80, 0, 9, 18},
            {0, 10, 20, 60, 240, 400, 60, 14, 7, 12, 960, 20, 20, 240, 0, 18, 28},
            {0, 9, 14, 100, 240, 400, 100, 8, 5, 12, 960, 16, 24, 240, 0, 17, 45}};
        return periods[pace][item];
    }

    bool pairs(Pace pace) const {
        static const unsigned apart[2][3] = {{5, 3, 4}, {3, 2, 3}};  // for groups of two, and larger ones
        if (limit_ < 2 || dropped(advance) || turn_ < angles_) return false;
        return turn_ % apart[limit_ > 2][pace] == 0;
    }

    bool dropped(int item) const { return dropped_ >> item & 1; }

    // a group holds one value at most that has never been answered, so that its failure names it, unless there is
    // nothing else to ask; each knock counter is an identifier of its own and can come twice
    bool fits(const Request& out, int item, bool strangers) const {
        if (!period(item, pace_usual) || dropped(item)) return false;
        if (out.holds(Item(item)) && (item != knock || !known(item))) return false;
        return known(item) || strangers || stranger(out) < 0;
    }

    int earliest(const Request& out, bool strangers) const {
        int best = -1;
        for (int i = 0; i < asked_items; ++i)
            if (fits(out, i, strangers) && (best < 0 || due_[i] < due_[best])) best = i;
        return best;
    }

    void take(Request& out, Item item, Pace pace) {
        due_[item] += period(item, pace);
        out.add(item, item == knock ? counter_ : 0);
        if (item == knock) counter_ = (counter_ + 1) % knock_counters;
    }

    unsigned limit_, cylinders_, turn_, edge_, counter_;
    unsigned dropped_, answered_;  // a bit for each value
    unsigned angles_;              // the turn from which the ignition is asked again
    unsigned due_[asked_items];
};
}
#endif
