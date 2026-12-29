// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// everything that one picture of Chrono shows, as texts and heights, so that two of them can be compared
#ifndef APPS_MY_DASHBOARD_CHRONO_VIEW_HPP
#define APPS_MY_DASHBOARD_CHRONO_VIEW_HPP
#include "apps/my-dashboard/chrono/book.hpp"

namespace chrono {
struct Note {
    Word name, value, unit;
    unsigned color;
};

// one side of the page: the last pull or braking, or the one going on
struct Wing {
    int awake;                 // the other side is dimmed while a run goes on
    Word title, value, unit;
    Note notes[places];
    Word badge;
    unsigned badge_color;
    Word first, last;          // the speeds under the chart's ends
    int slope, slope_bad;      // tenths of a percent, none leaves it out
    Word three[places];
    unsigned three_color[places];
    Word three_unit;
    short curve[points + 1];   // thousandths of the chart's height, over the part that is drawn
    int done;                  // that part in thousandths of its width, 0 for an empty chart
    int zone[2];               // where the timed interval begins and ends, the same way
    Word marks[2];             // its speeds, written at those places
    Word hints[2];             // what to do, on an empty chart
};

// between the two: what the driver feels now, or the run going on with its distance from the best one
struct Centre {
    int mode;                  // a Mode
    Word speed;
    int slope;
    int along, across;         // thousandths of g, as the body feels them: to the front and to the right
    int most[4];               // front, rear, left, right
    int trail[5][2];           // the latest places of the ball, the newest last
    int lit;                   // segments of the ring
    Word lead, gap, gap_unit;  // the words before the gap, or where the run began
    unsigned gap_color;
    Word value, unit, below, below_unit;
};

struct Row {
    Word span, values[places];
    int lit[places];           // squares under each value
};

enum Look { look_idle, look_pulling, look_braking, look_best };

struct View {
    int look;
    Wing wings[2];
    Centre centre;
    Row rows[spans];

    View() { memset(this, 0, sizeof *this); }
};
}
#endif
