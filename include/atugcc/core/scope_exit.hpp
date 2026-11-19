#pragma once

#include <type_traits>
#include <utility>

namespace atugcc::core {

// Runs f when the enclosing scope exits, whether normally or by an exception.
// Calling release() cancels execution of the cleanup action.
// F has to be callable without throwing, so a cleanup that can throw does not
// compile (a throwing destructor would invoke std::terminate) — write the
// callable as [&]() noexcept { ... }.
// [[nodiscard]] warns if a temporary guard is created and discarded at once,
// which would run immediately.
// ScopeExit is not movable, ensuring the guard stays in its original scope.
template <class F>
    requires std::is_nothrow_invocable_v<F&>
class [[nodiscard]] ScopeExit {
public:
    explicit ScopeExit(F f) noexcept(std::is_nothrow_move_constructible_v<F>)
        : f_(std::move(f)) {}

    ~ScopeExit() {
        if (active_) {
            f_();
        }
    }

    void release() noexcept {
        active_ = false;
    }

    ScopeExit(const ScopeExit&) = delete;
    ScopeExit& operator=(const ScopeExit&) = delete;
    ScopeExit(ScopeExit&&) = delete;
    ScopeExit& operator=(ScopeExit&&) = delete;

private:
    F f_;
    bool active_ = true;
};

template <class F>
ScopeExit(F) -> ScopeExit<F>;

} // namespace atugcc::core
