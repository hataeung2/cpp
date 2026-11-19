// Compile-fail check (spec 010-11 AC-3): code that is not the Owner cannot make a PassKey,
// so it cannot call a function that takes one. The FORBIDDEN line is the only one that may
// fail; without it this file builds (AC-5).
#include "atugcc/core/pass_key.hpp"

namespace {

class Keeper;

class Vault {
public:
    int open(atugcc::core::PassKey<Keeper>) { return 42; }
};

class Keeper {
public:
    int use(Vault& vault) { return vault.open({}); }
};

} // namespace

int main() {
    Vault vault;
    int result = Keeper{}.use(vault);
    result += vault.open({}); // FORBIDDEN: main is not Keeper
    return result == 0 ? 1 : 0;
}
