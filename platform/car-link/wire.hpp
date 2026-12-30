// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the MOST server's messages as bytes and as fields, without network or threads
#ifndef PLATFORM_CAR_LINK_WIRE_HPP
#define PLATFORM_CAR_LINK_WIRE_HPP

#include <stddef.h>
#include <stdint.h>
#include <vector>

namespace car {

typedef std::vector<uint8_t> Bytes;

struct Message {
    Message() : to(0), from(0), block(0), instance(0), function(0), operation(0), in_parts(false), report(false),
                tag(0), at_ms(0) {}
    uint16_t to, from;
    uint8_t block, instance;
    uint16_t function;
    uint8_t operation;
    bool in_parts, report;  // on sending: longer than one message on the network may be, and a status
    uint32_t tag;     // the server's return tag; 0 on sending means this client
    long long at_ms;  // arrival, monotonic clock
    Bytes data;
};

// a block that somebody offers; key is block * 256 + instance
struct Device {
    uint16_t address, key;
};

enum Kind { malformed, whole, segment, notice };

// Frame::value of a segment
enum { first_segment = 0x13, middle_segment = 0x14, last_segment = 0x15 };

struct Frame {
    Frame() : transmission(0), variant(0), value(0) {}
    int transmission, variant, value;
    Message message;
};

Kind readMessage(const uint8_t* bytes, size_t size, Frame& frame);
bool readRegistration(const uint8_t* bytes, size_t size, uint32_t& client, uint16_t& address);
bool readDirectory(const uint8_t* bytes, size_t size, std::vector<Device>& devices);

Bytes writeRegistration(const char* name);
Bytes writeControls(uint32_t client, const std::vector<uint16_t>& keys);
Bytes writeMessage(uint32_t client, const Message& message);

// joins segments; the server numbers none of them, so a lost middle one cannot be seen
class Assembler {
public:
    enum { most_open = 16, most_bytes = 65536, wait_ms = 5000 };
    Assembler() : dropped_(0) {}
    // true when the last segment completed a message, which is then in whole
    bool add(const Frame& frame, long long now_ms, Message& whole);
    void clear() { open_.clear(); }
    unsigned dropped() const { return dropped_; }

private:
    void drop(size_t at);
    void expire(long long now_ms);
    std::vector<Message> open_;  // at_ms is the time of the latest segment
    unsigned dropped_;
};

}

#endif
