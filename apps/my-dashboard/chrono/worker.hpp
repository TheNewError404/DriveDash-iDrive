// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// draws the pictures and saves the runs on a thread of its own, after everything else that the iDrive has to do
#ifndef APPS_MY_DASHBOARD_CHRONO_WORKER_HPP
#define APPS_MY_DASHBOARD_CHRONO_WORKER_HPP
#include "apps/my-dashboard/chrono/easel.hpp"
#include "apps/my-dashboard/chrono/low_thread.hpp"
#include "apps/my-dashboard/chrono/store.hpp"
#include "platform/exchange/held.hpp"
#include "platform/hmi-page/files.hpp"

namespace chrono {
class Worker {
public:
    explicit Worker(void (*log)(const char*))
        : log_(log), part_(0), size_(0), count_(0), total_ms_(0), running_(false), open_(false), unsaved_(false),
          closed_(false), lent_(false) {
        pthread_mutex_init(&mutex_, 0);
        pthread_cond_init(&changed_, 0);
    }

    // the page comes or goes: a picture made before is dropped, and all are drawn anew
    void reset() {
        const Held held(mutex_);
        easel_.forget();
        part_ = size_ = count_ = total_ms_ = 0;
        open_ = false;
        pthread_cond_signal(&changed_);
    }

    // false when there is no thread or no memory
    bool show(const View& view) {
        const Held held(mutex_);
        wanted_ = view;
        return open_ = easel_.prepare() && start();
    }

    void save(const Book& book) {
        const Held held(mutex_);
        book_ = book;
        unsaved_ = true;
        start();
    }

    // a finished picture stays untouched until taken(), also when the page is left meanwhile
    const unsigned char* ready(int& part, unsigned& size) {
        const Held held(mutex_);
        lent_ = size_ != 0;
        part = part_;
        size = size_;
        return lent_ ? easel_.picture() : 0;
    }
    void taken(bool accepted) {
        const Held held(mutex_);
        if (!accepted) easel_.forget(part_);
        size_ = 0;
        lent_ = false;
        pthread_cond_signal(&changed_);
    }
    // of the pictures since the page was shown, for a log: read without the mutex
    unsigned mean_ms() const { return count_ ? total_ms_ / count_ : 0; }

    void close() {
        if (end()) pthread_join(thread_, 0);
    }

private:
    // whether there is a thread that ends now
    bool end() {
        const Held held(mutex_);
        const bool first = !closed_;
        closed_ = true;
        pthread_cond_signal(&changed_);
        return first && running_;
    }

    // with the mutex held, as next to everything here
    bool start() {
        if (closed_) return false;
        pthread_cond_signal(&changed_);
        return running_ = running_ || start_low(thread_, run, this);
    }

    static void* run(void* self) {
        static_cast<Worker*>(self)->loop();
        return 0;
    }

    void loop() {
        pthread_mutex_lock(&mutex_);
        while (!closed_) {
            const int part = open_ ? easel_.next(wanted_) : -1;
            if (unsaved_) store();
            else if (part < 0) pthread_cond_wait(&changed_, &mutex_);
            else make(part);
        }
        pthread_mutex_unlock(&mutex_);
    }

    // drawn without the mutex, and packed once the picture before it was taken; then the thread rests
    void make(int part) {
        easel_.begin(part, wanted_);
        give_priority(count_ < parts);
        pthread_mutex_unlock(&mutex_);
        uint64_t since = hmi::now_ms();
        easel_.draw(part);
        unsigned took = unsigned(hmi::now_ms() - since);
        pthread_mutex_lock(&mutex_);
        while ((size_ || lent_) && open_ && !closed_) pthread_cond_wait(&changed_, &mutex_);
        if (!open_ || closed_) return easel_.forget(part);
        pthread_mutex_unlock(&mutex_);
        since = hmi::now_ms();
        const unsigned size = easel_.pack(part);
        took += unsigned(hmi::now_ms() - since);
        pthread_mutex_lock(&mutex_);
        // the page may have gone and come back meanwhile
        if (easel_.knows(part)) {
            part_ = part;
            size_ = size;
            ++count_;
            total_ms_ += took;
        }
        pthread_mutex_unlock(&mutex_);
        usleep((took < 300 ? took / 2 + 5 : 150) * 1000);
        pthread_mutex_lock(&mutex_);
    }

    void store() {
        const Book book = book_;
        unsaved_ = false;
        pthread_mutex_unlock(&mutex_);
        if (!save_book(book, text_)) log_("chrono: runs not saved");
        pthread_mutex_lock(&mutex_);
    }

    void (*const log_)(const char*);
    pthread_mutex_t mutex_;
    pthread_cond_t changed_;
    pthread_t thread_;
    Easel easel_;
    View wanted_;
    Book book_;
    int part_;       // the finished picture's
    unsigned size_;  // 0 without one
    volatile unsigned count_, total_ms_;
    bool running_, open_, unsaved_, closed_, lent_;  // lent_: iDrive is reading the picture
    char text_[Book::text_bytes];
};
}
#endif