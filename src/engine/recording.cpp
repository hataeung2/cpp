#include "atugcc/engine/recording.hpp"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "atugcc/core/scope_exit.hpp"

namespace atugcc::engine {

std::string toString(const RecordedCall& call) {
    std::string result = call.system + "." + call.op + "(";
    for (std::size_t i = 0; i < call.args.size(); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += call.args[i];
    }
    result += ")";
    return result;
}

void Recorder::setListener(Listener listener) {
    listener_ = std::move(listener);
    replaced_ = true;
}

void Recorder::add(core::PassKey<detail::BackendAccess>, RecordedCall call) {
    calls_.push_back(std::move(call));
    if (!listener_) {
        return;
    }
    RecordedCall copy = calls_.back();
    // The listener is taken out while it runs so setListener inside it cannot destroy
    // the running object; a new listener set inside stays, otherwise the old one comes
    // back, also on an exception.
    Listener running;
    running.swap(listener_);
    replaced_ = false;
    core::ScopeExit restore{[this, &running]() noexcept {
        if (!replaced_) {
            listener_.swap(running);
        }
        replaced_ = false;
    }};
    running(copy);
}

const std::vector<RecordedCall>& Recorder::calls() const noexcept {
    return calls_;
}

std::vector<std::string> Recorder::lines() const {
    std::vector<std::string> result;
    result.reserve(calls_.size());
    for (const auto& call : calls_) {
        result.push_back(toString(call));
    }
    return result;
}

void Recorder::clear() noexcept {
    calls_.clear();
}

} // namespace atugcc::engine
