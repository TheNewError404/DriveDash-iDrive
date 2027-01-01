// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// nbt_dash: reads the engine values that the car's CDS does not give, while the dashboard wants them
#include "apps/my-dashboard/reader/drives.hpp"
#include "apps/my-dashboard/reader/journal.hpp"
#include "apps/my-dashboard/reader/log.hpp"
#include "apps/my-dashboard/reader/others.hpp"
#include "apps/my-dashboard/reader/ram.hpp"
#include "apps/my-dashboard/reader/tunnel.hpp"

namespace dme {
namespace {
enum { idle_ms = 10000, instance_wait_ms = 1000, look_ms = 200, farewell_ms = 500, away_ms = 1000,
       shown_journal_ms = 60000, rest_journal_ms = 300000 };

volatile sig_atomic_t stopping = 0;
Journal journal;
Drives drives;

void stop(int) { stopping = 1; }

// ends when asked to, whatever the libraries write goes nowhere, and a closed connection is no reason to end
bool prepare() {
    signal(SIGTERM, stop);
    signal(SIGINT, stop);
    signal(SIGPIPE, SIG_IGN);
    const int nowhere = open("/dev/null", O_RDWR);
    return nowhere != -1 && dup2(nowhere, STDOUT_FILENO) != -1;
}

// an earlier copy that is about to quit gets a moment; one that stays serves this page too
bool only_copy() {
    const long long started = clock_ms();
    while (!stopping && clock_ms() - started < instance_wait_ms) {
        if (take_lock(RAM_DME_INSTANCE_LOCK)) return true;
        usleep(100000);
    }
    return false;
}

// another page's reader can hold the tunnel for some seconds after its page closed; in the background a page that is
// shown goes first; the drive goes on with the car's own data meanwhile
bool take_tunnel() {
    long long asked = clock_ms();
    while (!stopping) {
        const long long now = clock_ms();
        const Demand want = demand(now);
        if (!(want.rest && others_ask(now)) && take_lock(RAM_TUNNEL_LOCK)) return true;
        if (want.wanted) asked = now;
        if (now - asked >= idle_ms) return false;
        journal.poll(now);
        drives.tick(now, Record());
        usleep(want.rest ? 500000 : 100000);
    }
    return false;
}

// notices that another app needs the tunnel while the panel is closed; the reader then asks no more and quits when
// the last reply is in
class Farewell {
public:
    Farewell() : looked_ms_(0), since_ms_(0) {}

    bool begun(const Demand& want, bool away, long long now) {
        if (!since_ms_ && (want.rest || away) && now - looked_ms_ >= look_ms) {
            looked_ms_ = now;
            if (others_ask(now)) {
                since_ms_ = now;
                fprintf(stderr, "nbt_dash leaves the tunnel to another app\n");
            }
        }
        return since_ms_;
    }

    bool over(long long now) const { return since_ms_ && now - since_ms_ >= farewell_ms; }

private:
    long long looked_ms_, since_ms_;
};

Status run(Tunnel& tunnel) {
    long long asked = clock_ms();
    bool started = false;
    Log log(journal);
    Record record;
    Event event;
    Farewell farewell;
    while (!stopping) {
        const long long now = clock_ms();
        if (now < 0) return local_error;
        Demand want = demand(now);
        if (farewell.begun(want, !want.wanted && now - asked >= away_ms, now)) want = Demand();
        if (farewell.over(now)) return ok;
        if (want.wanted) asked = now;
        if (want.wanted && !started) {
            if (!tunnel.start(&stopping)) return link_error;
            started = true;
        }
        if (started) {
            const Status status = tunnel.poll(want, record, event);
            log.report(event, status, now);
            if (status != ok) return status;
            if (event.engine) drives.engine(*event.engine, event.index);
            if (event.fresh && !publish(record)) return local_error;
        }
        journal.poll(now);
        drives.tick(now, record);
        if (!want.wanted && now - asked >= idle_ms) return ok;
        usleep(!want.wanted ? 25000 : want.rest && !want.load ? 50000 : 10000);
    }
    return ok;
}

// without the DME the car's own data still make events; it ends with the visit, when another app needs the tunnel in
// the background, or after a while, so that the page gets a new reader
void keep_journal() {
    const long long started = clock_ms();
    const bool rest = demand(started).rest;
    while (!stopping) {
        const long long now = clock_ms();
        const Demand want = demand(now);
        if (!want.wanted || want.rest != rest) return;
        if (rest && others_ask(now)) return;
        if (now - started >= (rest ? rest_journal_ms : shown_journal_ms)) return;
        journal.poll(now);
        drives.tick(now, Record());
        usleep(100000);
    }
}
}
}

int main(int argc, char**) {
    using namespace dme;
    if (argc != 1) return usage;
    if (!prepare()) return local_error;
    if (!only_copy()) return locked;
    if (!take_tunnel()) return drives.flush(clock_ms()), ok;
    static Tunnel tunnel;
    const Status status = run(tunnel);
    unlink(RAM_DME_VALUES);
    unlink(RAM_DME_VALUES ".new");
    fprintf(stderr, "nbt_dash ended, %d\n", int(status));
    if (status != ok) keep_journal();
    stopping = 1;
    journal.store();
    drives.flush(clock_ms());
    // the MOST library keeps callbacks until the process ends
    _exit(status);
}
