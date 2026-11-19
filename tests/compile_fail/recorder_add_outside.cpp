// Compile-fail check (spec 060-01-01 AC-8): code outside the engine cannot call Recorder::add.
// add takes core::PassKey<detail::BackendAccess>, and only BackendAccess (src/engine/, not
// installed) can make that key, so neither user code nor a listener can record. The FORBIDDEN
// line is the only one that may fail; without it this file builds and links (atugcc_engine).
#include "atugcc/engine/recording.hpp"

int main() {
    atugcc::engine::Recorder recorder;
    const atugcc::engine::RecordedCall call{.system = "user", .op = "forge", .args = {}};
    recorder.add({}, call); // FORBIDDEN: main is not detail::BackendAccess
    return static_cast<int>(recorder.calls().size() + call.args.size());
}
