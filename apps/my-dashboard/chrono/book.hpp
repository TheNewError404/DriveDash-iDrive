// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what Chrono keeps for good: the three best and the last three runs of every interval, and the last pull and braking
#ifndef APPS_MY_DASHBOARD_CHRONO_BOOK_HPP
#define APPS_MY_DASHBOARD_CHRONO_BOOK_HPP
#include "apps/my-dashboard/chrono/spans.hpp"

namespace chrono {
enum { places = 3, steps = 40, points = 64 };

// one run as it is drawn; everything here is a short, so that the whole book is a list of numbers
struct Run {
    short kind;                 // a Mode
    short from, to;             // km/h at its beginning and its end
    short length, time;         // hundredths of a second for a pull, tenths of a metre for a braking; hundredths
    short peak;                 // hp of a pull, hundredths of g of a braking
    short head, second;         // the interval in large digits and another one, -1 for none
    short value, second_value;  // hundredths of a second or tenths of a metre
    short verdict, slope, best, fresh;  // of the interval in large digits; best: the best before it, 0 for none
    short begin, end;           // where that interval lies, in thousandths of the length
    short curve[points + 1];    // tenths of km/h, evenly over the length
};

struct Line {
    short best[places], slope[places];  // 0 for none, the best first
    short last[places], verdict[places];  // the newest first
    short curve[steps + 1];             // of the best run: time or way until each part of the speed was done
};

struct Outcome {
    int before;  // the best until now, 0 for none
    bool fresh;  // this one is better
};

class Book {
public:
    enum { count = (sizeof(Line) * spans + sizeof(Run) * 2) / sizeof(short), text_bytes = 7 * count + 64 };

    Book() { clear(); }
    void clear() {
        memset(lines_, 0, sizeof lines_);
        memset(runs_, 0, sizeof runs_);
        runs_[0].head = runs_[1].head = -1;
    }

    const Line& line(int i) const { return lines_[i]; }
    // the last pull or braking that timed an interval
    const Run& run(Mode mode) const { return runs_[mode == braking]; }
    void keep(const Run& run) { runs_[run.kind == braking] = run; }

    Outcome enter(int i, int value, int slope, Verdict verdict, const short* curve) {
        Line& l = lines_[i];
        const Outcome result = {l.best[0], verdict == fine && (!l.best[0] || value < l.best[0])};
        insert(l.last, 0, value);
        insert(l.verdict, 0, verdict);
        if (verdict != fine) return result;
        int rank = 0;
        while (rank < places && l.best[rank] && l.best[rank] <= value) ++rank;
        if (rank == places) return result;
        insert(l.best, rank, value);
        insert(l.slope, rank, slope);
        if (!rank) memcpy(l.curve, curve, sizeof l.curve);
        return result;
    }

    void forget_best() {
        for (int i = 0; i < spans; ++i) {
            Line& l = lines_[i];
            memset(l.best, 0, sizeof l.best);
            memset(l.slope, 0, sizeof l.slope);
            memset(l.curve, 0, sizeof l.curve);
        }
    }

    // as text: a first line that names the format, the numbers, and their sum last
    unsigned write(char* out) const {
        unsigned used = 0, sum = 0;
        put(out, used, title());
        for (int i = 0; i < count; ++i) {
            const int n = number(i);
            sum = sum * 31 + unsigned(n);
            put(out, used, Word().add(n).text);
            out[used++] = i % 20 == 19 ? '\n' : ' ';
        }
        put(out, used, Word().add(int(sum % 1000000)).text);
        out[used++] = '\n';
        return used;
    }

    // a file of another version or with an error is refused as a whole
    bool read(const char* text) {
        const unsigned size = strlen(title());
        if (strncmp(text, title(), size)) return false;
        text += size;
        Book next;
        unsigned sum = 0;
        int n = 0;
        for (int i = 0; i < count; ++i) {
            if (!parse(text, n) || n < -32768 || n > 32767) return false;
            next.number(i) = short(n);
            sum = sum * 31 + unsigned(n);
        }
        if (!parse(text, n) || n != int(sum % 1000000)) return false;
        *this = next;
        return true;
    }

private:
    // each set of intervals has its own
    static const char* title() { return book_title; }

    // the lines come first, the two runs after them
    short& number(int i) {
        const int inside = sizeof lines_ / sizeof(short);
        return i < inside ? reinterpret_cast<short*>(lines_)[i] : reinterpret_cast<short*>(runs_)[i - inside];
    }
    int number(int i) const { return const_cast<Book*>(this)->number(i); }

    static void insert(short* list, int rank, int value) {
        for (int i = places - 1; i > rank; --i) list[i] = list[i - 1];
        list[rank] = short(value);
    }

    static void put(char* out, unsigned& used, const char* text) {
        while (*text) out[used++] = *text++;
    }

    static bool parse(const char*& p, int& n) {
        while (*p == ' ' || *p == '\n') ++p;
        const bool negative = *p == '-';
        if (negative) ++p;
        if (*p < '0' || *p > '9') return false;
        for (n = 0; *p >= '0' && *p <= '9' && n < 10000000; ++p) n = n * 10 + *p - '0';
        if (negative) n = -n;
        return true;
    }

    Line lines_[spans];
    Run runs_[2];
};
}
#endif
