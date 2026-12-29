// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// what an app gives the page: its images, the car data it wants, and what it does with them
#ifndef PLATFORM_HMI_PAGE_SCREEN_HPP
#define PLATFORM_HMI_PAGE_SCREEN_HPP
#include <stdint.h>

namespace bmw {
class PluginApp;
}

namespace hmi {
// iDrive draws no more images than this on one page
enum { most_images = 60, most_feeds = 12, most_states = 4 };

// one property of the car's own data; one that stays quiet for quiet_ms is asked for
struct Feed {
    const char* property;
    unsigned interval_ms, quiet_ms;
    bool logged;  // its first message goes to the log
};

struct Layout {
    const unsigned* states;  // the states of the app's pages in its description, with a 0 after the last
    const Feed* feeds;
    unsigned feed_count;
    unsigned first_image, image_count;  // the image models of the first page
    unsigned tick_ms;
    const char* program;  // runs beside the page while that needs it
};

// the page calls everything but paint() and boxes() under one lock
class Screen {
public:
    virtual void deliver(unsigned feed, const char* text, uint64_t now) = 0;  // no text when it is of no use
    virtual void enter(unsigned state) = 0;
    virtual void leave() = 0;
    // one tick of the page that is shown; images only for the first one, whose images the page draws
    virtual void tick(uint64_t now, unsigned* images) = 0;
    // for the other pages, which draw themselves
    virtual void paint(bmw::PluginApp& page) = 0;
    // on every beat: the models outside the pages, such as those of the settings
    virtual void boxes(bmw::PluginApp& page) = 0;
    // the images of the first page as the description has them
    virtual void empty(unsigned* images) = 0;
    // one tick while no page is shown; false when there is nothing to do
    virtual bool rest(uint64_t now) = 0;
    virtual void rest_ends() = 0;

protected:
    ~Screen() {}
};
}
#endif
