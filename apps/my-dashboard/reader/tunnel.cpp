// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// finding the diagnostic service in the car's directory, and passing requests and replies between it and the session
#include "apps/my-dashboard/reader/tunnel.hpp"
#include <stdio.h>

namespace dme {
namespace {
// the service that passes on to the control units, and what one of its answers is marked with
enum { service = 0x06, instance = 0xF0, function = 0x050, service_key = service * 256 + instance, answer = 0xC };
enum { no_address = 0xFFFF, known_tag = 0xFFFF };  // the tag that this car has answered to

bool of_service(const car::Message& m) {
    return m.function == function && m.block == service && m.instance == instance;
}

// the one address under which the directory has the service, 0 when it is not there; false when that is not clear
bool find_service(const std::vector<car::Device>& devices, unsigned& address) {
    address = 0;
    for (size_t i = 0; i < devices.size(); ++i) {
        if (devices[i].key != service_key || !devices[i].address) continue;
        if (address && address != devices[i].address) return false;
        address = devices[i].address;
    }
    return address != no_address;
}
}

Tunnel::Tunnel()
    : link_(*this), session_(), over_(0), dme_(0), own_(0), connect_until_(0), rest_next_(0), rested_(false) {
    pthread_mutex_init(&mutex_, 0);
    pthread_cond_init(&asked_, 0);
}

bool Tunnel::start(const volatile sig_atomic_t* over) {
    over_ = over;
    const long long now = clock_ms();
    if (now < 0) return false;
    connect_until_ = now + 5000;
    pthread_t sender;
    return pthread_create(&sender, 0, send_all, this) == 0;
}

void Tunnel::up(uint16_t address) {
    const Held held(mutex_);
    if (own_) return session_.fail(link_error, "connected twice");
    own_ = address;
    connect_until_ = clock_ms() + 3000;
}

// before it was there the first time, the library goes on trying
void Tunnel::down() {
    const Held held(mutex_);
    if (own_) session_.fail(link_error, "connection lost");
}

void Tunnel::directory(const std::vector<car::Device>& devices) {
    const Held held(mutex_);
    unsigned address;
    const bool clear = find_service(devices, address);
    if (clear && (!dme_ || address == dme_)) dme_ = address;
    else session_.fail(registry_error, "the diagnostic service changed");
}

void Tunnel::message(const car::Message& m) {
    if (!of_service(m)) return;
    const Held held(mutex_);
    const bool for_another = own_ && m.to && m.to != own_;
    if (for_another) return;
    const long long now = clock_ms();
    const bool from_dme = dme_ && own_ && m.from == dme_ && m.to == own_ && m.operation == answer;
    if (from_dme) session_.receive(m.data.empty() ? 0 : &m.data[0], m.data.size(), now);
    else session_.disturbed("message from elsewhere", now);
}

// under the mutex, as the next one
void Tunnel::connected(long long now) {
    if (now < connect_until_) return;
    if (own_) session_.fail(registry_error, "no diagnostic service");
    else session_.fail(link_error, "no connection");
}

void Tunnel::go_on(const Demand& demand, long long now) {
    session_.take(now);
    if (!demand.wanted) return session_.cancel();
    const bool slow = demand.rest && !demand.load;
    if ((slow && now < rest_next_) || !session_.queue(now, demand.pace())) return;
    rest_next_ = now + rest_gap_ms;
    pthread_cond_signal(&asked_);
}

Status Tunnel::poll(const Demand& demand, Record& record, Event& event) {
    const Held held(mutex_);
    const long long now = clock_ms();
    if (demand.wanted && rested_ != demand.rest) {
        if (rested_) session_.renew();
        rested_ = demand.rest;
    }
    if (session_.check(now)) {
        if (own_ && dme_) go_on(demand, now);
        else connected(now);
    }
    event = session_.consume();
    record = session_.record();
    return session_.status();
}

// waits for the session's next request; false when there will be none
bool Tunnel::next(car::Message& request) {
    const Held held(mutex_);
    for (;;) {
        while (session_.status() == ok && !session_.queued()) pthread_cond_wait(&asked_, &mutex_);
        if (*over_ || session_.status() != ok) return false;
        if (!session_.begin(clock_ms())) continue;
        request = car::Message();
        request.to = dme_;
        request.block = service;
        request.instance = instance;
        request.function = function;
        request.tag = known_tag;
        request.data = encode(session_.wanted());
        return true;
    }
}

void* Tunnel::send_all(void* object) {
    Tunnel& tunnel = *static_cast<Tunnel*>(object);
    std::string error;
    if (!tunnel.link_.start("NBTPROJ_DIAG", std::vector<uint16_t>(1, service_key), error)) {
        fprintf(stderr, "nbt_dash cannot connect: %s\n", error.c_str());
        const Held held(tunnel.mutex_);
        tunnel.session_.fail(link_error, "not registered");
        return 0;
    }
    car::Message request;
    while (tunnel.next(request)) {
        // the reply can come before this returns
        const bool gone = tunnel.link_.send(request);
        const Held held(tunnel.mutex_);
        tunnel.session_.sent(gone, clock_ms());
    }
    return 0;
}
}
