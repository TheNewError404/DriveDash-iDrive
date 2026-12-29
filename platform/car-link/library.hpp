// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the plain C interface of the car's libsys_dsi_base.so.2, read from its machine code
#ifndef PLATFORM_CAR_LINK_LIBRARY_HPP
#define PLATFORM_CAR_LINK_LIBRARY_HPP

#include <stddef.h>
#include <stdint.h>
#include <string>

namespace car {
namespace dsi {

struct Party {
    int32_t first, second;
};

struct Channels {
    int32_t main, more;  // more carries what does not fit in one kernel message
};

// opens the data of every stream, received or sent
struct Info {
    uint32_t unused, type, id;
    int32_t sequence;
};

struct Stream {
    int32_t capacity, size, channel, read;
    uint8_t* data;
    int32_t failed;
    uint8_t header[40];
};

struct Client {
    uint32_t unused[2];
    int32_t id;
    volatile int32_t running;
    Party server, self;
    char name[128];
    int32_t major, minor, received, exit_code;
    Channels own, remote;
    int32_t unused_more, sequence, notification;
    void (*attached)(Client*);
    void (*detached)(Client*);
    void (*response)(Client*, Stream*, const Info*, int sequence);
    void (*internal)(int, int);
    void (*ended)(int exit_code);
};

typedef char StreamSize[sizeof(Stream) == 0x40 ? 1 : -1];
typedef char ClientSize[sizeof(Client) == 0xE0 ? 1 : -1];
typedef char CallbackPlace[offsetof(Client, attached) == 0xCC ? 1 : -1];

}

struct Library {
    int (*init)();
    int (*client_init)(dsi::Client*, const char* interface, const char* role, int major, int minor);
    int (*client_run)(dsi::Client*);
    int (*client_stop)(dsi::Client*, int exit_code);
    int (*create_id)();
    void (*open_stream)(dsi::Stream*);
    void (*close_stream)(dsi::Stream*);
    int (*write)(dsi::Stream*, const void* bytes, int size, int alignment);
    int (*timed_send)(dsi::Stream*, const dsi::Channels*, int command, dsi::Party server, dsi::Party self,
                      const dsi::Info*, uint32_t timeout_ms);

    // false and the reason in error when the library or one of its functions is missing
    bool open(std::string& error);
};

}

#endif
