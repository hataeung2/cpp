// Compile-fail check (spec 010-11 AC-3): a PassKey cannot be forged with std::bit_cast,
// because its user-provided destructor makes it not trivially copyable (deleted copy and move
// alone are not enough on Clang). The FORBIDDEN line is the only one that may fail; without it
// this file builds (AC-5).
#include <bit>

#include "atugcc/core/pass_key.hpp"

namespace {

class Keeper;

struct Empty {};

} // namespace

int main() {
    [[maybe_unused]] Empty empty;
    [[maybe_unused]] auto forged = std::bit_cast<atugcc::core::PassKey<Keeper>>(empty); // FORBIDDEN: forged key
    return 0;
}
