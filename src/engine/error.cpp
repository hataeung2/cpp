#include "atugcc/engine/error.hpp"

namespace atugcc::engine {

std::string_view toString(EngineError error) noexcept {
    switch (error) {
        case EngineError::BackendNotBuilt:
            return "BackendNotBuilt";
        case EngineError::BackendInitFailed:
            return "BackendInitFailed";
        case EngineError::InvalidConfig:
            return "InvalidConfig";
        case EngineError::NotOnMainThread:
            return "NotOnMainThread";
    }
    return "unknown";
}

} // namespace atugcc::engine
