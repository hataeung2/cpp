#include "atugcc/backend/error.hpp"

namespace atugcc::backend {

std::string_view toString(BackendError error) noexcept {
    switch (error) {
        case BackendError::BackendNotBuilt:
            return "BackendNotBuilt";
        case BackendError::InvalidConfig:
            return "InvalidConfig";
        case BackendError::ConnectFailed:
            return "ConnectFailed";
        case BackendError::QueryFailed:
            return "QueryFailed";
        case BackendError::NullValue:
            return "NullValue";
        case BackendError::TypeMismatch:
            return "TypeMismatch";
        case BackendError::NoSuchColumn:
            return "NoSuchColumn";
    }
    return "unknown";
}

} // namespace atugcc::backend
