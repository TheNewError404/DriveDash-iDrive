// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// load the car's DSI library and look up its functions
#include "platform/car-link/library.hpp"
#include <dlfcn.h>
#include <string.h>

namespace car {
namespace {

#define DSI_FOLDER "/opt/sys/lib/"

void* load(const char* name, std::string& error) {
    void* library = dlopen(name, RTLD_NOW | RTLD_GLOBAL);
    if (!library) library = dlopen((std::string(DSI_FOLDER) + name).c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!library) {
        const char* reason = dlerror();
        error = std::string("cannot load ") + name + ": " + (reason ? reason : "unknown reason");
    }
    return library;
}

template <typename Function>
bool find(void* library, const char* name, Function& function, std::string& error) {
    void* address = dlsym(library, name);
    if (!address) {
        error = std::string("libsys_dsi_base has no ") + name;
        return false;
    }
    memcpy(&function, &address, sizeof function);
    return true;
}

}

bool Library::open(std::string& error) {
    // the base library needs this one, which the loader may not find by itself
    if (!load("libsys_dsi_servicebroker.so.2", error)) return false;
    void* base = load("libsys_dsi_base.so.2", error);
    return base && find(base, "DSIInit", init, error) && find(base, "DSIClientInit", client_init, error) &&
           find(base, "DSIClientRun", client_run, error) && find(base, "DSIClientStop", client_stop, error) &&
           find(base, "DSICreateId", create_id, error) && find(base, "DSIOpen", open_stream, error) &&
           find(base, "DSIClose", close_stream, error) && find(base, "DSIWrite", write, error) &&
           find(base, "DSITimedSend", timed_send, error);
}

}
