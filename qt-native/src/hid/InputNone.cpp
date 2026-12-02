// Platforms without input emulation: button actions are only logged.
#include "Actions.h"

namespace hid {

InputSink *createInputSink(std::string *error) {
    if (error) *error = "input emulation is not available on this platform";
    return nullptr;
}

} // namespace hid
