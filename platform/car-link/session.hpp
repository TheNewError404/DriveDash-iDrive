// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what the receiving thread and the callers of a Link share
#ifndef PLATFORM_CAR_LINK_SESSION_HPP
#define PLATFORM_CAR_LINK_SESSION_HPP

#include "platform/exchange/held.hpp"
#include "platform/car-link/library.hpp"
#include "platform/car-link/link.hpp"
#include <pthread.h>

namespace car {

enum { request = 0x100, subscription = 0x101 };
enum { ask_controls = 1, ask_message = 2, ask_registration = 0xF };

struct Session {
    dsi::Client client;  // first: the library's callbacks get its address
    Library library;
    std::string name;
    std::vector<uint16_t> keys;
    pthread_t thread;
    pthread_mutex_t state, sending, delivery;  // delivery and sending are taken before state
    Listener* listener;                        // under delivery
    bool attached, up, closing, ended;         // under state
    uint32_t client_id;
    uint16_t address;
    Counts counts;
    Assembler assembler;  // receiving thread only

    Session(Listener& owner, const char* own_name, const std::vector<uint16_t>& wanted);
    ~Session();
    void run();
    bool post(uint32_t type, uint32_t id, const Bytes& payload, unsigned timeout_ms);

private:
    Session(const Session&);
    Session& operator=(const Session&);
};

}

#endif
