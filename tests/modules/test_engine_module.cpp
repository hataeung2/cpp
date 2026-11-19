// Verifies public engine API usage via import atugcc.engine (spec 060-01 AC-4, spec 060-01-01 AC-4).
#include <gtest/gtest.h>

#include <expected>
#include <string>
#include <string_view>
#include <vector>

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

TEST(EngineModule, RecordingThroughModule) {
    const atugcc::engine::RecordedCall call{.system = "window", .op = "resize", .args = {"800", "600"}};
    EXPECT_EQ(atugcc::engine::toString(call), "window.resize(800, 600)");

    const atugcc::engine::RecordedCall copy{.system = "window", .op = "resize", .args = {"800", "600"}};
    EXPECT_EQ(call, copy);

    atugcc::engine::Recorder recorder;
    EXPECT_TRUE(recorder.calls().empty());
    EXPECT_TRUE(recorder.lines().empty());

    recorder.setListener(atugcc::engine::Recorder::Listener{[](const atugcc::engine::RecordedCall&) {}});
    recorder.clear();
}

} // namespace
