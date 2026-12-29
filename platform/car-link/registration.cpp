// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// registration with the MOST server and what it sends, on the library's receiving thread
#include "platform/car-link/session.hpp"
#include <string.h>
#include <time.h>

namespace car {
namespace {

enum { result = 0x200, attribute = 0x202, send_command = 7, handshake_ms = 500 };
const uint32_t registered = 0x80000000u, incoming = 0x80000001u, directory = 0xC0000001u;

Session& sessionOf(dsi::Client* client) { return *reinterpret_cast<Session*>(client); }

long long nowMs() {
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000LL + now.tv_nsec / 1000000;
}

void tellDown(Session& s) {
    Held one(s.delivery);
    if (s.listener) s.listener->down();
}

void onAttached(dsi::Client* client) {
    Session& s = sessionOf(client);
    {
        Held guard(s.state);
        s.attached = true;
    }
    const bool asked = s.post(request, ask_registration, writeRegistration(s.name.c_str()), handshake_ms) &&
                       s.post(subscription, directory, Bytes(), handshake_ms) &&
                       s.post(subscription, incoming, Bytes(), handshake_ms);
    if (!asked) tellDown(s);
}

void onDetached(dsi::Client* client) {
    Session& s = sessionOf(client);
    bool was_up;
    {
        Held guard(s.state);
        was_up = s.up;
        s.attached = s.up = false;
    }
    // the library closes the channel after this call, so a send in progress has to end first
    { Held idle(s.sending); }
    s.assembler.clear();
    if (was_up) tellDown(s);
}

void onRegistered(Session& s, const uint8_t* bytes, size_t size) {
    uint32_t id;
    uint16_t address;
    const bool valid = readRegistration(bytes, size, id, address);
    {
        Held guard(s.state);
        if (!valid) ++s.counts.malformed;
        if (!valid || s.up) return;
    }
    if (!s.keys.empty() && !s.post(request, ask_controls, writeControls(id, s.keys), handshake_ms)) {
        tellDown(s);
        return;
    }
    {
        Held guard(s.state);
        s.client_id = id;
        s.address = address;
        s.up = true;
    }
    Held one(s.delivery);
    if (s.listener) s.listener->up(address);
}

void onMessage(Session& s, const uint8_t* bytes, size_t size) {
    Frame frame;
    const long long now_ms = nowMs();
    const Kind kind = readMessage(bytes, size, frame);
    Message joined;
    const bool complete = kind == segment && s.assembler.add(frame, now_ms, joined);
    Message& message = complete ? joined : frame.message;
    const bool wanted = kind == whole || complete;
    {
        Held guard(s.state);
        if (kind == malformed) ++s.counts.malformed;
        if (kind == notice) ++s.counts.notices;
        if (wanted) ++s.counts.messages;
        s.counts.dropped = s.assembler.dropped();
        if (!wanted || !s.up) return;
    }
    message.at_ms = now_ms;
    Held one(s.delivery);
    if (s.listener) s.listener->message(message);
}

void onResponse(dsi::Client* client, dsi::Stream* stream, const dsi::Info* info, int) {
    Session& s = sessionOf(client);
    if (!stream->data || stream->size < int(sizeof *info)) return;
    const uint8_t* bytes = stream->data + sizeof *info;
    const size_t size = stream->size - sizeof *info;
    if (info->type == result && info->id == registered) onRegistered(s, bytes, size);
    if (info->type == result && info->id == incoming) onMessage(s, bytes, size);
    if (info->type != attribute || info->id != directory) return;
    std::vector<Device> devices;
    if (readDirectory(bytes, size, devices)) {
        Held one(s.delivery);
        if (s.listener) s.listener->directory(devices);
    } else {
        Held guard(s.state);
        ++s.counts.malformed;
    }
}

}

void Session::run() {
    library.client_init(&client, "DSYSMOSTServer", "MOSTSubSystemIntel", 4, 4);
    client.attached = &onAttached;
    client.detached = &onDetached;
    client.response = &onResponse;
    library.client_run(&client);
    bool asked;
    {
        Held guard(state);
        asked = closing;
    }
    if (!asked) tellDown(*this);
    Held guard(state);
    ended = true;
}

bool Session::post(uint32_t type, uint32_t id, const Bytes& payload, unsigned timeout_ms) {
    Held one(sending);
    {
        Held guard(state);
        if (!attached || closing) return false;
    }
    dsi::Stream stream;
    library.open_stream(&stream);
    const int size = int(payload.size());
    const dsi::Info info = {0, type, id, library.create_id()};
    const bool sent = (!size || library.write(&stream, &payload[0], size, 4) == size) &&
                      !library.timed_send(&stream, &client.remote, send_command, client.server, client.self, &info,
                                          timeout_ms);
    library.close_stream(&stream);
    return sent;
}

}
