// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// hands the finished pictures of Chrono over to iDrive, and says on the page when there are none
#ifndef APPS_MY_DASHBOARD_PAGE_PICTURES_HPP
#define APPS_MY_DASHBOARD_PAGE_PICTURES_HPP
#include "apps/my-dashboard/chrono/chrono.hpp"
#include "apps/my-dashboard/page/ids.hpp"
#include "apps/my-dashboard/page/picture_trial.hpp"
#include "platform/hmi-page/framework.hpp"

namespace dash {
class Pictures {
public:
    Pictures()
        : worker_(hmi::note), picture_model_(0), notice_model_(0), notice_(-1), sent_(0), refused_(0),
          worst_ms_(0), able_(true) {}

    bool off() const { return trial_.off(); }

    // these four under the page's lock; the models are those of the page that is entered
    void enter(int picture_model, int notice_model) {
        picture_model_ = picture_model;
        notice_model_ = notice_model;
        notice_ = -1;
        sent_ = refused_ = worst_ms_ = 0;
        worker_.reset();
    }
    void show(const chrono::View& look) {
        const bool able = worker_.show(look);
        if (able_ && !able) hmi::note("chrono: no thread or memory");
        able_ = able;
    }
    void leave() {
        worker_.reset();
        trial_.end();
        if (!sent_ && !refused_) return;
        char line[96];
        snprintf(line, sizeof line, "chrono: %u pictures, %u refused, slowest %u ms", sent_, refused_, worst_ms_);
        hmi::note(line);
        sent_ = refused_ = 0;
    }

    // without the lock: the picture that is ready, one per tick
    void paint(bmw::PluginApp& page) {
        if (trial_.off() || !able_) return tell(page, notice_off);
        int part = 0;
        unsigned size = 0;
        const unsigned char* bytes = worker_.ready(part, size);
        if (!bytes) {
            if (!sent_ && !refused_) tell(page, notice_starting);
            return;
        }
        const uint64_t start = hmi::now_ms();
        if (!trial_.begin(start)) return tell(page, notice_off);
        const bool ok = page.updateModel(picture_model_ + part, bmw::Image(bytes, size));
        const uint64_t end = hmi::now_ms();
        worker_.taken(ok);
        count(ok, unsigned(end - start), size);
        if (ok) trial_.accepted(end);
        if (ok || (refused_ > 3 && !sent_)) tell(page, ok ? notice_none : notice_off);
    }

    void save(const chrono::Book& book) { worker_.save(book); }
    void close() { worker_.close(); }

private:
    void count(bool ok, unsigned took, unsigned size) {
        char line[96];
        if (sent_ + refused_ == 0) {
            snprintf(line, sizeof line, "chrono: first picture %s, %u bytes in %u ms", ok ? "accepted" : "refused",
                     size, took);
            hmi::note(line);
        }
        ++(ok ? sent_ : refused_);
        if (took > worst_ms_) worst_ms_ = took;
        if (!ok || sent_ % 100 != 50) return;
        snprintf(line, sizeof line, "chrono: a picture takes %u ms to draw", worker_.mean_ms());
        hmi::note(line);
    }

    void tell(bmw::PluginApp& page, int notice) {
        if (notice == notice_) return;
        if (page.updateModel(notice_model_, bmw::ImageID(img_notice + notice))) notice_ = notice;
    }

    chrono::Worker worker_;
    PictureTrial trial_;
    int picture_model_, notice_model_;
    int notice_;  // the one on the page, -1 while that is unknown
    unsigned sent_, refused_, worst_ms_;
    bool able_;
};
}
#endif