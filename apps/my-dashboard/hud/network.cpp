// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what goes to the MOST, and what comes from it
#include "network.hpp"
#include "diary.hpp"
#include "platform/exchange/held.hpp"
#include <process.h>
#include <spawn.h>
#include <string.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

namespace hud {
bool Network::start(const char* name) {
    std::string error;
    if (!link_.start(name, std::vector<uint16_t>(), error)) {
        hud::say("%s", error.c_str());
        return false;
    }
    for (int i = 0; i < 400 && !up_; ++i) usleep(20000);
    return up_;
}

bool Network::send(const Order& o) {
    car::Message m = request(cluster, o.block, o.function, o.op);
    m.in_parts = o.tx == 1;
    m.report = o.block == guidance;
    m.data.assign(o.body, o.body + o.length);
    return up_ && link_.send(m);
}

void Network::ask_night(uint64_t now) {
    if (!car_ || (asked_ && now < asked_ + 20000)) return;
    asked_ = now;
    link_.send(request(car_, 0x05, 0xC31, get));
}

void Network::report(const char* what, int a, int b) {
    if (a || b) hud::say("%s %d %d", what, a, b);
    else hud::say("%s", what);
    written_ = true;
}

bool Network::written() {
    const bool yes = written_;
    written_ = false;
    return yes;
}

int Network::stop_android() {
    const int seen = shell("pidin ar | grep '[n]bt_cluster' >/dev/null");
    if (seen < 0) report("cannot look for the drawing of Android Auto", 0, 0);
    if (seen) return 0;
    // once at the start and once for each phone plugged in; more means that something restarts it
    if (++stopped_ > 6) return -1;
    shell("slay -f nbt_cluster >/dev/null 2>&1");
    return 1;
}

void Network::collect(std::deque<Message>& place) {
    const Held k(lock_);
    place.swap(messages_);
}

Car Network::car_now() {
    const Held k(lock_);
    const bool valid = revs_ == 0 || (revs_ > 0 && hud::now() < revs_at_ + 2000);
    const Car a = {valid ? revs_ : -1, gear_, 0, night_};
    return a;
}

int Network::shell(const char* line) {
    const int done = spawnlp(P_WAIT, "sh", "sh", "-c", line, NULL);
    return done == -1 || !WIFEXITED(done) ? -1 : WEXITSTATUS(done);
}

car::Message Network::request(unsigned a, unsigned block, unsigned function, unsigned op) {
    car::Message m;
    m.to = uint16_t(a);
    m.block = uint8_t(block);
    m.function = uint16_t(function);
    m.operation = uint8_t(op);
    m.tag = any_tag;
    return m;
}

void Network::directory(const std::vector<car::Device>& all) {
    for (size_t i = 0; i < all.size(); ++i)
        if (all[i].key == 0x0500) car_ = all[i].address;
}

void Network::message(const car::Message& m) {
    if (m.instance) return;
    if (m.block == 0x05 && m.operation > 8) car_says(m);
    if (m.block != drawing || (m.from != cluster && m.operation > 8)) return;
    Message one;
    memset(&one, 0, sizeof one);
    one.when = hud::now();
    one.from = m.from;
    one.to = m.to;
    one.function = m.function;
    one.op = m.operation;
    one.length = unsigned(m.data.size());
    if (one.length) memcpy(one.body, &m.data[0], one.length < sizeof one.body ? one.length : sizeof one.body);
    const Held k(lock_);
    if (messages_.size() < 500) messages_.push_back(one);
}

void Network::car_says(const car::Message& m) {
    static const char lever[] = {'-', 'N', 'R', 'P', '-', '1', '2', '3', '4', '5', '6', '7', '8'};
    const Held k(lock_);
    if (m.function == 0xCD0 && m.data.size() >= 2) {
        const unsigned quarters = m.data[0] << 8 | m.data[1];
        revs_ = quarters < 0xFF00 ? int(quarters / 4) : -1;
        revs_at_ = hud::now();
    } else if (m.function == 0x228 && m.data.size() >= 1) {
        gear_ = m.data[0] < sizeof lever ? lever[m.data[0]] : '-';
    } else if (m.function == 0xC31 && m.data.size() >= 1) {
        // 1 is day, 2 is night; anything else changes nothing
        if (m.data[0] == 1 || m.data[0] == 2) night_ = m.data[0] == 2;
    }
}
}
