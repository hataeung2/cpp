// Compile-fail check (spec 010-11 AC-3): ScopeExit accepts only a cleanup that cannot throw,
// because a throwing destructor would call std::terminate. The FORBIDDEN line is the only one
// that may fail; without it this file builds (AC-5).
#include "atugcc/core/scope_exit.hpp"

int main() {
    int count = 0;
    {
        atugcc::core::ScopeExit safe{[&]() noexcept { ++count; }};
        atugcc::core::ScopeExit unsafe{[&] { ++count; }}; // FORBIDDEN: the lambda may throw
    }
    return count == 0 ? 1 : 0;
}
