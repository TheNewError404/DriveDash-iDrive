// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// makes the pictures of the page's three parts, and knows what each of them shows
#ifndef APPS_MY_DASHBOARD_CHRONO_EASEL_HPP
#define APPS_MY_DASHBOARD_CHRONO_EASEL_HPP
#include "apps/my-dashboard/chrono/png.hpp"
#include "apps/my-dashboard/chrono/scene.hpp"
#include <new>
#include <stdlib.h>

namespace chrono {
class Easel {
public:
    Easel() : room_(0), last_(0) { forget(); }

    // the memory is taken when the page is first shown, and kept
    bool prepare() {
        if (room_) return true;
        void* memory = malloc(sizeof(Room));
        if (memory) room_ = new (memory) Room;
        return memory != 0;
    }

    void forget() { memset(known_, 0, sizeof known_); }
    void forget(int part) { known_[part] = false; }
    bool knows(int part) const { return known_[part]; }

    // the parts take turns; one that shows what it should is left out, -1 for none
    int next(const View& wanted) const {
        for (int i = 1; i <= parts; ++i) {
            const int part = (last_ + i) % parts;
            if (!known_[part] || !Scene::same(drawn_[part], wanted, part)) return part;
        }
        return -1;
    }

    void begin(int part, const View& wanted) {
        drawn_[part] = wanted;
        known_[part] = true;
        last_ = part;
    }

    // these two take their time and touch nothing that the others do
    void draw(int part) {
        Canvas canvas(room_->pixels, part_left(part), part_size(part));
        room_->scene.draw(canvas, drawn_[part], part);
    }
    unsigned pack(int part) {
        Canvas canvas(room_->pixels, part_left(part), part_size(part));
        return room_->packer.pack(canvas, room_->picture, sizeof room_->picture);
    }

    const unsigned char* picture() const { return room_->picture; }

private:
    struct Room {
        Scene scene;
        Packer packer;
        unsigned pixels[part_width * page_height];
        unsigned char picture[256 * 1024];
    };

    Room* room_;
    View drawn_[parts];
    bool known_[parts];
    int last_;
};
}
#endif
