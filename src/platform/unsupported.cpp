#include <stdexcept>

#include "platform/system.hpp"

namespace check::platform {
    json displays() {
        throw std::runtime_error("display enumeration is unavailable on this platform");
    }

    json windows() {
        throw std::runtime_error("window enumeration is unavailable on this platform");
    }
} // namespace check::platform
