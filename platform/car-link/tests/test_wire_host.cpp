// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// deterministic tests of the byte layouts with invented bytes
#include "platform/car-link/wire.hpp"
#include <stdio.h>
#include <string.h>

namespace {
using namespace car;

int failures = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            ++failures; \
            printf("line %d: %s\n", __LINE__, #condition); \
        } \
    } while (0)

// from 0x1234 to 0x2345, block 0x21, instance 0x43, function 0x765, operation 0xC, tag 9
Bytes frame(int transmission, int variant, int value, const char* text) {
    Bytes b;
    const int numbers[] = {transmission, variant, value};
    for (unsigned i = 0; i < 3; ++i) {
        b.push_back(uint8_t(numbers[i]));
        b.insert(b.end(), 3, uint8_t(0));
    }
    const uint8_t route[] = {0x45, 0x23, 0x34, 0x12, 0x21, 0x43, 0x65, 0x07, 0x0C, 0xEE, 0xEE, 0xEE, 9, 0, 0, 0};
    b.insert(b.end(), route, route + sizeof route);
    b.push_back(uint8_t(strlen(text)));
    b.insert(b.end(), 3, uint8_t(0));
    b.insert(b.end(), text, text + strlen(text));
    return b;
}

Kind read(const Bytes& b, Frame& f) { return readMessage(&b[0], b.size(), f); }

bool holds(const Message& m, const char* text) {
    return m.data.size() == strlen(text) && !memcmp(&m.data[0], text, m.data.size());
}

void testMessage() {
    Frame f;
    Bytes b = frame(0, 2, 0, "hello");
    CHECK(read(b, f) == whole);
    const Message& m = f.message;
    CHECK(m.to == 0x2345 && m.from == 0x1234 && m.block == 0x21 && m.instance == 0x43);
    CHECK(m.function == 0x765 && m.operation == 0xC && m.tag == 9 && holds(m, "hello"));
    for (size_t size = 0; size < b.size(); ++size) CHECK(readMessage(&b[0], size, f) == malformed);
    CHECK(readMessage(NULL, 40, f) == malformed);
    b[28] = b[29] = b[30] = b[31] = 0xFF;
    CHECK(read(b, f) == malformed);
    CHECK(read(frame(0, 2, 0, ""), f) == whole && f.message.data.empty());
}

void testNotices() {
    Frame f;
    for (int value = 4; value <= 9; ++value) CHECK(read(frame(0, 2, value, "x"), f) == notice);
    CHECK(read(frame(0, 1, 0, "x"), f) == notice);
    CHECK(read(frame(0, 2, 0x13, "x"), f) == notice);
    CHECK(read(frame(1, 2, 0x13, "x"), f) == segment);
    CHECK(read(frame(1, 2, 0x16, "x"), f) == notice);
    CHECK(read(frame(1, 2, 0, "x"), f) == whole);
}

bool add(Assembler& a, int value, const char* text, long long now_ms, Message& m, uint8_t instance = 0x43) {
    Frame f;
    Bytes b = frame(1, 2, value, text);
    b[17] = instance;
    CHECK(read(b, f) == segment);
    return a.add(f, now_ms, m);
}

void testSegments() {
    Assembler a;
    Message m;
    CHECK(!add(a, 0x13, "one", 0, m) && !add(a, 0x13, "uno", 1, m, 0x44));
    CHECK(!add(a, 0x14, "two", 2, m) && add(a, 0x15, "due", 3, m, 0x44) && holds(m, "unodue"));
    CHECK(add(a, 0x15, "end", 4, m) && holds(m, "onetwoend") && a.dropped() == 0);
    CHECK(!add(a, 0x14, "stray", 5, m) && !add(a, 0x15, "stray", 5, m) && a.dropped() == 2);
    CHECK(!add(a, 0x13, "lost", 6, m) && !add(a, 0x13, "new", 7, m) && a.dropped() == 3);
    CHECK(add(a, 0x15, "er", 8, m) && holds(m, "newer"));
    CHECK(!add(a, 0x13, "slow", 10, m) && !add(a, 0x15, "late", 11 + Assembler::wait_ms, m) && a.dropped() == 5);
    for (int i = 0; i <= Assembler::most_open; ++i) add(a, 0x13, "many", 20, m, uint8_t(i));
    CHECK(a.dropped() == 6 && !add(a, 0x15, "gone", 20, m, 0) && add(a, 0x15, "kept", 20, m, 1));
    a.clear();
    int parts = 0;
    add(a, 0x13, "start", 30, m);
    while (a.dropped() == 7 && ++parts < 100000) add(a, 0x14, "0123456789012345", 30, m);
    CHECK(parts == Assembler::most_bytes / 16);
}

void testRegistration() {
    uint32_t client = 0;
    uint16_t address = 0;
    const uint8_t answer[] = {7, 0, 0, 0, 0x45, 0x23};
    CHECK(readRegistration(answer, sizeof answer, client, address) && client == 7 && address == 0x2345);
    CHECK(!readRegistration(answer, 5, client, address));
    const uint8_t name[] = {3, 0, 0, 0, 'A', 'B', 0};
    CHECK(writeRegistration("AB") == Bytes(name, name + sizeof name));
    const uint8_t controls[] = {7, 0, 0, 0, 1, 0, 0, 0, 0x43, 0x21};
    CHECK(writeControls(7, std::vector<uint16_t>(1, 0x2143)) == Bytes(controls, controls + sizeof controls));
}

void testDirectory() {
    std::vector<Device> d;
    const uint8_t two[] = {2, 0, 0, 0, 0x34, 0x12, 0x43, 0x21, 0x35, 0x12, 0x44, 0x21};
    CHECK(readDirectory(two, sizeof two, d) && d.size() == 2 && d[1].address == 0x1235 && d[1].key == 0x2144);
    CHECK(!readDirectory(two, sizeof two - 1, d) && d.empty() && !readDirectory(two, 3, d));
    const uint8_t huge[] = {0xFF, 0xFF, 0xFF, 0xFF, 1, 2, 3, 4};
    CHECK(!readDirectory(huge, sizeof huge, d));
}

void testSending() {
    Message m;
    m.to = 0x2345; m.from = 0x1234; m.block = 0x21; m.instance = 0x43; m.function = 0x765; m.operation = 1;
    m.data.assign(2, 0xAB);
    const Bytes b = writeMessage(7, m);
    Frame f;
    CHECK(b.size() == 38 && b[0] == 7 && b[8] == 1);
    CHECK(readMessage(&b[4], b.size() - 4, f) == notice && f.variant == 1 && f.message.to == m.to);
    CHECK(f.message.from == m.from && f.message.function == m.function && f.message.tag == 7);
    CHECK(f.message.data == m.data && f.transmission == 0);
    m.in_parts = true;
    CHECK(writeMessage(7, m)[4] == 1 && writeMessage(7, m)[8] == 1);
    m.in_parts = false;
    m.report = true;
    CHECK(writeMessage(7, m)[4] == 0 && writeMessage(7, m)[8] == 2);
}

}

int main() {
    testMessage();
    testNotices();
    testSegments();
    testRegistration();
    testDirectory();
    testSending();
    printf("wire: %d failures\n", failures);
    return failures != 0;
}
