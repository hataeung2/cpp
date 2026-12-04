#pragma once

// Error type of the backend layer (spec 030-01). The backend layer has its own error type
// because it depends on core only, never on the engine (spec 030-01 Assumption 2).

#include <expected>
#include <string_view>

namespace atugcc::backend {

// A value exists only when a caller acts differently on it; details go to the config's logger.
enum class BackendError {
    // The chosen backend is not compiled into this build
    BackendNotBuilt,
    // A field of the config has a value create rejects
    InvalidConfig,
    // No connection: the server refused or is unreachable, or the object was moved from
    ConnectFailed,
    // The statement failed (syntax, constraint, or no scripted answer)
    QueryFailed,
    // The column is NULL and the requested type cannot hold NULL
    NullValue,
    // The column text does not convert to the requested type, or is out of its range
    TypeMismatch,
    // The column index is not smaller than the row's column count
    NoSuchColumn,
};

template <typename T>
using Expected = std::expected<T, BackendError>;

// Returns the enumerator name; a value outside the enumeration (made by a cast) returns "unknown".
[[nodiscard]] std::string_view toString(BackendError error) noexcept;

} // namespace atugcc::backend
