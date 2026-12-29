// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// nbt_link_try [seconds]: prints what the MOST server sends, then asks three times for the engine speed
#include "platform/car-link/car-link.hpp"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

namespace {

enum { engine_block = 0x05, engine_key = engine_block << 8, speed_function = 0xCD0, operation_get = 1 };
enum { questions = 3, longest_s = 600 };

unsigned long nowMs() {
    timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return now.tv_sec * 1000UL + now.tv_nsec / 1000000;
}

class Printer : public car::Listener {
public:
    Printer() : own_(0), engine_(0) { pthread_mutex_init(&lock_, NULL); }
    ~Printer() { pthread_mutex_destroy(&lock_); }

    void up(uint16_t address) {
        set(own_, address);
        printf("%lu connected %04X\n", nowMs(), address);
    }
    void down() {
        set(own_, 0);
        printf("%lu disconnected\n", nowMs());
    }
    void message(const car::Message& m) {
        printf("%lu %02X %03X %X %u ", static_cast<unsigned long>(m.at_ms), m.block, m.function, m.operation,
               unsigned(m.data.size()));
        // only engine data in full: other blocks can carry the position or the chassis number
        for (size_t i = 0; m.block == engine_block && i < m.data.size(); ++i) printf("%02X", m.data[i]);
        printf("\n");
    }
    void directory(const std::vector<car::Device>& devices) {
        uint16_t found = 0;
        for (size_t i = 0; i < devices.size(); ++i)
            if (devices[i].key == engine_key) found = devices[i].address;
        set(engine_, found);
        printf("%lu directory %u, engine data at %04X\n", nowMs(), unsigned(devices.size()), found);
    }
    uint16_t engine() {
        pthread_mutex_lock(&lock_);
        const uint16_t address = own_ ? engine_ : 0;
        pthread_mutex_unlock(&lock_);
        return address;
    }

private:
    Printer(const Printer&);
    Printer& operator=(const Printer&);
    void set(uint16_t& place, uint16_t value) {
        pthread_mutex_lock(&lock_);
        place = value;
        pthread_mutex_unlock(&lock_);
    }
    pthread_mutex_t lock_;
    uint16_t own_, engine_;
};

void ask(car::Link& link, Printer& printer) {
    car::Message question;
    question.to = printer.engine();
    question.block = engine_block;
    question.function = speed_function;
    question.operation = operation_get;
    const unsigned long started = nowMs();
    const bool sent = question.to && link.send(question);
    printf("%lu question %s after %lu ms\n", nowMs(), sent ? "sent" : "failed", nowMs() - started);
}

}

int main(int count, char** words) {
    const int seconds = count > 1 ? atoi(words[1]) : 15;
    if (seconds < 1 || seconds > longest_s) {
        fprintf(stderr, "nbt_link_try [seconds, 1 to %d]\n", longest_s);
        return 2;
    }
    Printer printer;
    car::Link link(printer);
    std::string error;
    if (!link.start("NBT_LINK_TRY", std::vector<uint16_t>(1, engine_key), error)) {
        fprintf(stderr, "%s\n", error.c_str());
        return 1;
    }
    sleep(seconds);
    for (int i = 0; i < questions; ++i) {
        ask(link, printer);
        sleep(1);
    }
    const car::Counts counts = link.counts();
    const unsigned long started = nowMs();
    const bool clean = link.stop();
    printf("messages %u, notices %u, malformed %u, dropped %u\n", counts.messages, counts.notices, counts.malformed,
           counts.dropped);
    printf("closed %s in %lu ms\n", clean ? "cleanly" : "with its thread left behind", nowMs() - started);
    fflush(stdout);
    _exit(counts.messages && clean ? 0 : 1);
}
