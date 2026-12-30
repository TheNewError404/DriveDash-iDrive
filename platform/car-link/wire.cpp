// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// little endian fields, each aligned to its own size from the start of the payload
#include "platform/car-link/wire.hpp"
#include <string.h>

namespace car {
namespace {

enum { variant_control = 1, variant_info = 2, transmission_segmented = 1, info_received = 0 };

class Reader {
public:
    Reader(const uint8_t* bytes, size_t size) : bytes_(bytes), size_(bytes ? size : 0), at_(0), good_(true) {}
    uint32_t number(size_t width) {
        const size_t start = (at_ + width - 1) / width * width;
        if (!good_ || start > size_ || size_ - start < width) {
            good_ = false;
            return 0;
        }
        uint32_t value = 0;
        for (size_t i = 0; i < width; ++i) value |= uint32_t(bytes_[start + i]) << (8 * i);
        at_ = start + width;
        return value;
    }
    const uint8_t* rest() const { return bytes_ + at_; }
    size_t left() const { return good_ ? size_ - at_ : 0; }
    bool good() const { return good_; }

private:
    const uint8_t* bytes_;
    size_t size_, at_;
    bool good_;
};

void put(Bytes& out, uint32_t value, size_t width) {
    while (out.size() % width) out.push_back(0);
    for (size_t i = 0; i < width; ++i) out.push_back(uint8_t(value >> (8 * i)));
}

}

Kind readMessage(const uint8_t* bytes, size_t size, Frame& frame) {
    Reader in(bytes, size);
    frame.transmission = int(in.number(4));
    frame.variant = int(in.number(4));
    frame.value = 0;
    if (frame.variant == variant_control || frame.variant == variant_info) frame.value = int(in.number(4));
    Message& m = frame.message;
    m.to = uint16_t(in.number(2));
    m.from = uint16_t(in.number(2));
    m.block = uint8_t(in.number(1));
    m.instance = uint8_t(in.number(1));
    m.function = uint16_t(in.number(2));
    m.operation = uint8_t(in.number(1));
    m.tag = in.number(4);
    const uint32_t length = in.number(4);
    m.data.clear();
    if (!in.good() || length > in.left()) return malformed;
    m.data.assign(in.rest(), in.rest() + length);
    if (frame.variant != variant_info) return notice;
    if (frame.value == info_received) return whole;
    const bool part = frame.value >= first_segment && frame.value <= last_segment;
    return part && frame.transmission == transmission_segmented ? segment : notice;
}

bool readRegistration(const uint8_t* bytes, size_t size, uint32_t& client, uint16_t& address) {
    Reader in(bytes, size);
    client = in.number(4);
    address = uint16_t(in.number(2));
    return in.good() && address != 0;
}

bool readDirectory(const uint8_t* bytes, size_t size, std::vector<Device>& devices) {
    devices.clear();
    Reader in(bytes, size);
    const uint32_t count = in.number(4);
    if (!in.good() || count > in.left() / 4) return false;
    for (uint32_t i = 0; i < count; ++i) {
        Device device;
        device.address = uint16_t(in.number(2));
        device.key = uint16_t(in.number(2));
        devices.push_back(device);
    }
    return true;
}

Bytes writeRegistration(const char* name) {
    Bytes out;
    const size_t length = strlen(name) + 1;
    put(out, uint32_t(length), 4);
    out.insert(out.end(), name, name + length);
    return out;
}

Bytes writeControls(uint32_t client, const std::vector<uint16_t>& keys) {
    Bytes out;
    put(out, client, 4);
    put(out, uint32_t(keys.size()), 4);
    for (size_t i = 0; i < keys.size(); ++i) put(out, keys[i], 2);
    return out;
}

Bytes writeMessage(uint32_t client, const Message& m) {
    Bytes out;
    put(out, client, 4);
    put(out, m.in_parts ? transmission_segmented : 0, 4);
    put(out, m.report ? variant_info : variant_control, 4);
    put(out, 0, 4);
    put(out, m.to, 2);
    put(out, m.from, 2);
    put(out, m.block, 1);
    put(out, m.instance, 1);
    put(out, m.function, 2);
    put(out, m.operation, 1);
    put(out, m.tag ? m.tag : client, 4);
    put(out, uint32_t(m.data.size()), 4);
    out.insert(out.end(), m.data.begin(), m.data.end());
    return out;
}

}
