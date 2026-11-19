// Module atugcc.engine: the public engine API for `import atugcc.engine;` (spec 060-01).
//
// A wrapper module like atugcc.core: the global module fragment includes the public engine
// headers and the module exports their public names with using-declarations. The headers stay
// the source of truth; a new public name in an engine header is added here in the same change.
module;

#include "atugcc/engine/error.hpp"
#include "atugcc/engine/recording.hpp"

export module atugcc.engine;

export namespace atugcc::engine {
// error.hpp
using ::atugcc::engine::EngineError;
using ::atugcc::engine::Expected;
using ::atugcc::engine::Result;
using ::atugcc::engine::toString;

// recording.hpp
// toString is already exported above; both overloads come with the one using-declaration.
using ::atugcc::engine::RecordedCall;
using ::atugcc::engine::Recorder;
} // namespace atugcc::engine
