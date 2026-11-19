#include <gtest/gtest.h>

#include <type_traits>

#include "atugcc/core/pass_key.hpp"

namespace {

class Keeper;

class Vault {
public:
    int open(atugcc::core::PassKey<Keeper>) {
        return 42;
    }
};

class Keeper {
public:
    int use(Vault& vault) {
        return vault.open({});
    }
};

TEST(PassKey, OwnerCanCall) {
    Vault vault;
    EXPECT_EQ(Keeper{}.use(vault), 42);
}

TEST(PassKey, KeyIsNotCopyableOrMovable) {
    using Key = atugcc::core::PassKey<Keeper>;

    static_assert(!std::is_copy_constructible_v<Key>);
    static_assert(!std::is_move_constructible_v<Key>);
    static_assert(!std::is_copy_assignable_v<Key>);
    static_assert(!std::is_move_assignable_v<Key>);
    static_assert(!std::is_trivially_copyable_v<Key>);
    static_assert(!std::is_default_constructible_v<Key>);

    SUCCEED();
}

} // namespace
