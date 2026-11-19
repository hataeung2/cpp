#include <gtest/gtest.h>

#include <stdexcept>
#include <type_traits>
#include <vector>

#include "atugcc/core/scope_exit.hpp"

namespace {

TEST(ScopeExit, RunsOnNormalExit) {
    int count = 0;
    {
        atugcc::core::ScopeExit guard{[&]() noexcept {
            ++count;
        }};
        EXPECT_EQ(count, 0);
    }
    EXPECT_EQ(count, 1);
}

TEST(ScopeExit, RunsOnException) {
    int count = 0;
    auto throwingAction = [&]() {
        atugcc::core::ScopeExit guard{[&]() noexcept {
            ++count;
        }};
        throw std::runtime_error("simulated error");
    };
    EXPECT_THROW(throwingAction(), std::runtime_error);
    EXPECT_EQ(count, 1);
}

TEST(ScopeExit, ReleaseCancels) {
    int count = 0;
    {
        atugcc::core::ScopeExit guard{[&]() noexcept {
            ++count;
        }};
        guard.release();
    }
    EXPECT_EQ(count, 0);
}

TEST(ScopeExit, NestedRunInReverseOrder) {
    std::vector<int> executionOrder;
    {
        atugcc::core::ScopeExit guard1{[&]() noexcept {
            executionOrder.push_back(1);
        }};
        atugcc::core::ScopeExit guard2{[&]() noexcept {
            executionOrder.push_back(2);
        }};
    }
    const std::vector<int> expected = {2, 1};
    EXPECT_EQ(executionOrder, expected);
}

TEST(ScopeExit, TypeTraits) {
    auto noexceptLambda = []() noexcept {};
    using Guard = atugcc::core::ScopeExit<decltype(noexceptLambda)>;

    static_assert(!std::is_copy_constructible_v<Guard>);
    static_assert(!std::is_move_constructible_v<Guard>);
    static_assert(!std::is_copy_assignable_v<Guard>);
    static_assert(!std::is_move_assignable_v<Guard>);

    atugcc::core::ScopeExit guard{noexceptLambda};
    static_assert(std::is_same_v<decltype(guard), Guard>);

    SUCCEED();
}

} // namespace
