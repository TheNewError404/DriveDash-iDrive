<!-- SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0 -->
# car-link

Connects a program on the NBT Classic head unit (QNX 6.5, x86) to the car's MOST server, `/opt/sys/bin/most`, through
`libsys_dsi_base.so.2`, the plain C library that is already in `/opt/sys/lib`. That library is loaded when the program
runs; nothing of it is copied here.

## Use

Include `platform/car-link/car-link.hpp` and compile `library.cpp`, `wire.cpp`, `assembler.cpp`, `registration.cpp` and
`link.cpp`.

```cpp
class Mine : public car::Listener {
    void up(uint16_t address);                              // registered under this address
    void down();                                            // server gone, or no connection
    void message(const car::Message& message);
    void directory(const std::vector<car::Device>& all);    // who offers which block
};
Mine mine;
car::Link link(mine);
std::string error;
if (!link.start("MY_NAME", std::vector<uint16_t>(1, 0x06F0), error)) return report(error);
car::Message question;                                      // to, block, instance, function, operation, data
bool taken = link.send(question);                           // from a thread of your own
link.stop();
```

- The listener is called on the receiving thread. `send` waits for the server, up to its time limit, and reception goes
  on meanwhile, unless it is called from inside the listener.
- `true` from `send` means that the server took the message, not that the other device did.
- Messages for other clients arrive too. A reply is yours when `message.to` is your own address.
- After a `down` the library waits for the server and `up` comes again by itself.
- `stop` takes at most 3 seconds. When it returns `false` the library did not let go; the program should then exit.
- `send` carries at most 4004 bytes.
- Set `in_parts` for a piece of something longer, such as a picture, and `report` for a status that nobody asked for.

## Files

| File | Job |
|---|---|
| `library` | loads the car's library and names what is missing |
| `wire`, `assembler` | bytes to message and back, segments, no network or threads |
| `session`, `registration`, `link` | registration, receiving, sending, closing |
| `tests/test_wire_host.cpp` | layouts, cut and false lengths, lost segments |
| `tests/nbt_link_try.cpp` | listens on the car, then asks for the engine speed |

## Where the facts come from

| Fact | Source |
|---|---|
| Functions, `Client` and `Stream` layout, callbacks, time limit | machine code of `libsys_dsi_base.so.2` |
| Server name and version 4.4 | a connection logged on the car |
| Request and answer numbers, field order and alignment | BMW's own client and server stub in `libimp_sys_most_base_nbt.so` |
| Sender and target order | the same library, and the logged messages |
| Segments: transmission 1, value 0x13 first, 0x14 middle, 0x15 last | `handleSegmentedMessages` in the same library |
| Values 4 to 9: outcome of a message that was sent | the same library and the server `most` |

Apart from 0 and the segments, every value counts as a notice and is not delivered. Segments carry no number, so a lost middle one cannot
be noticed.
