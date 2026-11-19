#pragma once

// Engine-wide error type for create() of every engine system facade (spec 060-01).
// The engine has its own error type because core must not know engine concepts.

#include <expected>
#include <string_view>

namespace atugcc::engine {

enum class EngineError {
    // The chosen backend is not compiled into this build
    BackendNotBuilt,
    // The backend library failed to start (details go to the core log)
    BackendInitFailed,
    // A field of a <System>Config has a value create rejects
    InvalidConfig,
    // A main-thread-only system was called from another thread
    NotOnMainThread,
};

template <typename T>
using Expected = std::expected<T, EngineError>;

using Result = std::expected<void, EngineError>;

// Returns the enumerator name; a value outside the enumeration (made by a cast) returns "unknown".
[[nodiscard]] std::string_view toString(EngineError error) noexcept;

} // namespace atugcc::engine
