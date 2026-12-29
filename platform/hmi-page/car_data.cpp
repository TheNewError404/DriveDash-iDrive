// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// subscribing to the car's data and asking for them
#include "platform/hmi-page/car_data.hpp"
#include "platform/hmi-page/files.hpp"
#include <stdio.h>

namespace hmi {
namespace {
// an answer takes milliseconds; a property that this car does not have never gets one
enum { answer_ms = 5000, patient = 3, rare_ms = 60000 };
enum { longest_text = 160 };

// the messages are plain ASCII in wide characters; false when it is not, or does not fit
bool narrow(const bmw::WideText& from, char* to) {
    const unsigned short* const wide = from.data();
    if (!wide) return false;
    for (unsigned i = 0; i < longest_text; ++i) {
        if (wide[i] > 127) return false;
        to[i] = char(wide[i]);
        if (!to[i]) return true;
    }
    return false;
}

void note_feed(const char* what, const char* property, const char* text) {
    char line[180];
    snprintf(line, sizeof line, "car data, %s %s %s", what, property, text);
    note(line);
}
}

CarData::CarData(bmw::PluginApp& page, const Layout& layout, Screen& screen, pthread_mutex_t& lock)
    : page_(page), layout_(layout), screen_(screen), lock_(lock), lines_(), subscribed_(false), listening_(false) {
    for (unsigned i = 0; i < layout_.feed_count; ++i) {
        lines_[i].data = this;
        lines_[i].feed = i;
    }
}

// for as long as iDrive runs: taking a handler away could meet a message on its way to it
void CarData::subscribe() {
    if (subscribed_) return;
    subscribed_ = true;
    for (unsigned i = 0; i < layout_.feed_count; ++i) {
        bmw::Text name(layout_.feeds[i].property);
        const bmw::DataHandler handler = {&lines_[i], receive};
        page_.cdsAddPropertyChangedEventHandler(name, layout_.feeds[i].interval_ms, handler);
    }
    note("car data, subscribed");
}

void CarData::ask_all() {
    for (unsigned i = 0; i < layout_.feed_count; ++i) lines_[i].missed = 0;
}

bool CarData::due(Line& line, uint64_t now) {
    if (line.asked) {
        if (now - line.asked < unsigned(line.missed < patient ? answer_ms : rare_ms)) return false;
        line.late = true;
        if (++line.missed == patient) note_feed("no answer for", layout_.feeds[line.feed].property, "");
    } else if (now < line.heard || now - line.heard < layout_.feeds[line.feed].quiet_ms) return false;
    line.asked = now;
    return true;
}

// marked as asked before the question goes out, because the answer can come first
void CarData::ask(uint64_t now) {
    for (unsigned i = 0; subscribed_ && i < layout_.feed_count; ++i) {
        pthread_mutex_lock(&lock_);
        const bool wanted = due(lines_[i], now);
        pthread_mutex_unlock(&lock_);
        if (!wanted) continue;
        bmw::Text name(layout_.feeds[i].property);
        const bmw::DataHandler handler = {&lines_[i], receive};
        page_.cdsGetPropertyAsync(name, handler);
    }
}

void CarData::report_silent() {
    for (unsigned i = 0; i < layout_.feed_count; ++i)
        if (!lines_[i].heard) note_feed("never heard", layout_.feeds[i].property, "");
}

// on a thread of iDrive's
bool CarData::receive(void* object, const bmw::WideText& wide) {
    Line& line = *static_cast<Line*>(object);
    char text[longest_text];
    const bool whole = narrow(wide, text);
    pthread_mutex_lock(&line.data->lock_);
    line.data->take(line, whole ? text : 0);
    pthread_mutex_unlock(&line.data->lock_);
    return true;
}

void CarData::take(Line& line, const char* text) {
    const uint64_t now = now_ms();
    const bool late = line.late;
    line.late = false;
    line.asked = 0;
    line.missed = 0;
    line.heard = now;
    if (late || !listening_) return;
    const Feed& feed = layout_.feeds[line.feed];
    if (feed.logged && !line.known) note_feed("first", feed.property, text ? text : "of no use");
    line.known = true;
    screen_.deliver(line.feed, text, now);
}
}
