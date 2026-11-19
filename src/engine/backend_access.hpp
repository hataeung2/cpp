#pragma once

// Internal, not installed; engine backends and engine unit tests record through it (spec 060-01-01 §2.1).

#include <utility>

#include "atugcc/engine/recording.hpp"

namespace atugcc::engine::detail {

struct BackendAccess {
    static void record(Recorder& recorder, RecordedCall call) {
        recorder.add({}, std::move(call));
    }
};

} // namespace atugcc::engine::detail
