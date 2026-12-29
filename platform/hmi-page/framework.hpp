// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// the few classes of iDrive's own program that a page meets
// their names and arguments are part of the symbols in the head unit's libraries, so none of them can be changed;
// the members only keep the room that iDrive's code fills
#ifndef PLATFORM_HMI_PAGE_FRAMEWORK_HPP
#define PLATFORM_HMI_PAGE_FRAMEWORK_HPP

namespace bmw {
class IDispatcher;
class Bundle;
class Parcel;

template<class Char> class BasicString {
public:
    BasicString(const Char*);
    ~BasicString();
    const Char* data() const { return text_; }

private:
    Char* text_;
};
typedef BasicString<char> Text;
typedef BasicString<unsigned short> WideText;

// who is called, and with which function; without an object iDrive drops the call and says nothing
template<class Answer, class Message, class, class, class> struct Delegate {
    void* object;
    Answer (*function)(void*, Message);
};
typedef Delegate<bool, const Parcel&, void, void, void> Handler;
typedef Delegate<bool, const WideText&, void, void, void> DataHandler;

// what comes with an event: here a yes or a no
class Parcel {
public:
    Parcel();
    explicit Parcel(bool);
    bool readBool(bool&) const;

private:
    unsigned room_[5];
};

class ImageID {
public:
    explicit ImageID(unsigned);

private:
    unsigned room_[2];
};

class TextID {
public:
    explicit TextID(unsigned);

private:
    unsigned room_[2];
};

class BufferStream {
public:
    ~BufferStream();

private:
    unsigned room_[6];
};

// a picture that the page has made itself
class Image {
public:
    Image(const unsigned char*, unsigned);

private:
    Text name_;
    BufferStream bytes_;
    unsigned room_;
};

// something to be done on iDrive's own thread
class Runnable {
public:
    virtual ~Runnable() {}
    virtual void run() = 0;
};

class PluginApp {
public:
    PluginApp(IDispatcher&, Text, const Bundle&, const Bundle&);
    ~PluginApp();
    bool start();
    void stop();
    void post(Runnable*, unsigned delay_ms);

    // buttons and boxes by their action, states by their number and event 1
    void addHandler(unsigned action, const Handler&);
    void addHandler(unsigned state, unsigned event, const Handler&);
    void triggerEvent(unsigned);
    void triggerEvent(unsigned, const Parcel&);

    bool updateModel(unsigned, const ImageID&);
    bool updateModel(unsigned, const Image&);
    bool updateModel(unsigned, const TextID&);
    bool updateModel(unsigned, const char*);
    void updateModel(unsigned, bool);

    // the car's own data by name: once, and at every change
    void cdsGetPropertyAsync(Text&, const DataHandler&);
    void cdsAddPropertyChangedEventHandler(Text&, unsigned interval_ms, const DataHandler&);

private:
    unsigned room_[1024];
};
}
#endif
