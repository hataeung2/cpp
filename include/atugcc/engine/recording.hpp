#pragma once

// Common recording types for engine system contracts (spec 060-01-01).
// Tests compare RecordedCall structures directly; lessons print toString() output.

#include <functional>
#include <string>
#include <vector>

#include "atugcc/core/pass_key.hpp"

namespace atugcc::engine {

namespace detail {
struct BackendAccess;
}

struct RecordedCall {
    std::string system;             // "window", "input", "rhi"
    std::string op;                 // the facade or backend operation, camelCase: "pumpEvents"
    std::vector<std::string> args;  // deterministic values: no addresses, no wall-clock time
    friend bool operator==(const RecordedCall&, const RecordedCall&) = default;
};

[[nodiscard]] std::string toString(const RecordedCall& call);

// Collects RecordedCall instances from engine backends (spec 060-01-01).
// The class is not thread-safe, used on the thread that runs the main-thread-only systems.
// CONTRACT: the recording systems are main-thread only (060-01 rule 8), a lock would tell the reader that several threads write.
//
// Listener behaviour: called once per add, after the call is appended, with a copy;
// may call clear() or setListener() from inside; an exception from the listener leaves
// add and the call stays recorded, the listener stays attached.
class Recorder {
public:
    using Listener = std::move_only_function<void(const RecordedCall&)>;

    void setListener(Listener listener);

    // Only engine backends can call add (core::PassKey, spec 010-11): user code cannot record,
    // so a listener cannot recurse into add.
    void add(core::PassKey<detail::BackendAccess> key, RecordedCall call);

    // The reference from calls() stays valid until the next add or clear.
    // CONTRACT: a copy per read would cost every frame, and lines() already returns values.
    [[nodiscard]] const std::vector<RecordedCall>& calls() const noexcept;

    [[nodiscard]] std::vector<std::string> lines() const;

    void clear() noexcept;

private:
    std::vector<RecordedCall> calls_;
    Listener listener_;
    bool replaced_ = false;
};

} // namespace atugcc::engine
