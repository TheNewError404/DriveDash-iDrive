// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the diary of the program: a line of text for each thing seen, with the head unit's clock in front
#ifndef APPS_MY_DASHBOARD_HUD_DIARY_HPP
#define APPS_MY_DASHBOARD_HUD_DIARY_HPP
#include <stdint.h>

namespace hud {
// milliseconds since the head unit started
uint64_t now();

// at the end of the file, which starts again when it is large; the MOST library prints to nowhere
bool open_diary(const char* name);
// into the queue only: the caller may be the MOST thread, which must not wait
void say(const char* format, ...);
// what does not pass at once stays in front for the next round, up to a limit
void flush();
// flush, and onto the disk
void save();
// a line from a process that has no diary open
void add_note(const char* name, const char* text);
}
#endif
