// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// starting, sending and stopping, as the owner of the connection sees them
#include "platform/car-link/link.hpp"
#include "platform/car-link/session.hpp"
#include <string.h>
#include <unistd.h>

namespace car {
namespace {

enum { stop_ms = 2800, look_ms = 10, longest_send_ms = 2000 };
enum { most_data = 4056 - 16 - 36 };  // what one kernel message holds beside the headers

void* receive(void* session) {
    static_cast<Session*>(session)->run();
    return NULL;
}

bool hasEnded(Session& s) {
    Held guard(s.state);
    return s.ended;
}

}

Session::Session(Listener& owner, const char* own_name, const std::vector<uint16_t>& wanted)
    : client(), library(), name(own_name), keys(wanted), thread(), state(), sending(), delivery(), listener(&owner),
      attached(false), up(false), closing(false), ended(false), client_id(0), address(0), counts(), assembler() {
    pthread_mutex_init(&state, NULL);
    pthread_mutex_init(&sending, NULL);
    pthread_mutex_init(&delivery, NULL);
}

Session::~Session() {
    pthread_mutex_destroy(&delivery);
    pthread_mutex_destroy(&sending);
    pthread_mutex_destroy(&state);
}

bool Link::start(const char* name, const std::vector<uint16_t>& keys, std::string& error) {
    if (session_) {
        error = "already started";
        return false;
    }
    Session* s = new Session(listener_, name, keys);
    if (s->library.open(error)) {
        s->library.init();
        if (!pthread_create(&s->thread, NULL, &receive, s)) {
            session_ = s;
            return true;
        }
        error = "cannot start the receiving thread";
    }
    delete s;
    return false;
}

bool Link::send(const Message& message, unsigned timeout_ms) {
    if (!session_ || message.data.size() > most_data) return false;
    Message full = message;
    uint32_t id;
    {
        Held guard(session_->state);
        if (!session_->up) return false;
        if (!full.from) full.from = session_->address;
        id = session_->client_id;
    }
    if (timeout_ms > longest_send_ms) timeout_ms = longest_send_ms;
    return session_->post(request, ask_message, writeMessage(id, full), timeout_ms);
}

bool Link::stop() {
    if (!session_) return true;
    Session& s = *session_;
    {
        Held guard(s.state);
        s.closing = true;
    }
    bool asked = false;
    for (int waited_ms = 0; waited_ms < stop_ms && !hasEnded(s); waited_ms += look_ms) {
        // before running is set the library has no channel to be told on
        if (!asked && s.client.running) asked = !s.library.client_stop(&s.client, 0);
        usleep(look_ms * 1000);
    }
    if (hasEnded(s)) {
        pthread_join(s.thread, NULL);
        session_ = NULL;
        delete &s;
        return true;
    }
    // the thread still uses the session, which therefore stays in memory
    if (!pthread_mutex_trylock(&s.delivery)) {
        s.listener = NULL;
        pthread_mutex_unlock(&s.delivery);
    }
    pthread_detach(s.thread);
    session_ = NULL;
    return false;
}

Counts Link::counts() const {
    const Counts none = {0, 0, 0, 0};
    if (!session_) return none;
    Held guard(session_->state);
    return session_->counts;
}

}
