// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// one connection to the car's MOST server, with its own receiving thread
#ifndef PLATFORM_CAR_LINK_LINK_HPP
#define PLATFORM_CAR_LINK_LINK_HPP

#include "platform/car-link/wire.hpp"
#include <string>

namespace car {

// called on the receiving thread, one at a time; none of them may call Link::stop
class Listener {
public:
    virtual ~Listener() {}
    // registered; address is this client's own, and up can come again after a down
    virtual void up(uint16_t address) = 0;
    // the server is gone or the connection could not be opened
    virtual void down() = 0;
    // also carries messages for other clients: compare message.to with the own address
    virtual void message(const Message& message) = 0;
    virtual void directory(const std::vector<Device>& devices) = 0;
};

struct Counts {
    unsigned messages, notices, malformed, dropped;  // dropped: segments and messages left incomplete
};

struct Session;

class Link {
public:
    explicit Link(Listener& listener) : listener_(listener), session_(NULL) {}
    ~Link() { stop(); }

    // keys: the blocks to be connected to, block * 256 + instance; at once false when the library is unusable
    bool start(const char* name, const std::vector<uint16_t>& keys, std::string& error);

    // waits for the server, at most timeout_ms (up to 2000); messages keep arriving meanwhile
    // from and tag may stay 0; must not run at the same time as stop
    bool send(const Message& message, unsigned timeout_ms = 1000);

    // within 3 seconds; false when the library did not let go and its thread was left behind
    bool stop();

    Counts counts() const;

private:
    Link(const Link&);
    Link& operator=(const Link&);
    Listener& listener_;
    Session* session_;
};

}

#endif
