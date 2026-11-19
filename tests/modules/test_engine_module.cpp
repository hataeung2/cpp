// Verifies public engine API usage via import atugcc.engine (spec 060-01 AC-4).
#include <gtest/gtest.h>

#include <expected>
#include <string_view>

import atugcc.engine;

namespace {

atugcc::engine::Expected<int> makeEngineValue(int input) {
    if (input > 0) {
        return input;
    }
    return std::unexpected(atugcc::engine::EngineError::InvalidConfig);
}

TEST(EngineModule, ErrorTypeThroughModule) {
    const auto validResult = makeEngineValue(42);
    ASSERT_TRUE(validResult.has_value());
    EXPECT_EQ(*validResult, 42);

    const auto errorResult = makeEngineValue(-1);
    ASSERT_FALSE(errorResult.has_value());
    EXPECT_EQ(errorResult.error(), atugcc::engine::EngineError::InvalidConfig);

    EXPECT_EQ(atugcc::engine::toString(atugcc::engine::EngineError::NotOnMainThread), "NotOnMainThread");

    const atugcc::engine::Result defaultResult{};
    EXPECT_TRUE(defaultResult.has_value());
}

} // namespace
