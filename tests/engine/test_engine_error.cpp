#include <gtest/gtest.h>

#include <expected>
#include <set>
#include <string_view>

#include "atugcc/engine/error.hpp"

namespace {

using atugcc::engine::EngineError;
using atugcc::engine::Expected;
using atugcc::engine::Result;
using atugcc::engine::toString;

TEST(EngineError, EveryValueHasDistinctNonEmptyName) {
    constexpr EngineError kAllValues[] = {
        EngineError::BackendNotBuilt,
        EngineError::BackendInitFailed,
        EngineError::InvalidConfig,
        EngineError::NotOnMainThread,
    };

    std::set<std::string_view> names;
    for (const auto value : kAllValues) {
        const auto name = toString(value);
        EXPECT_FALSE(name.empty());
        EXPECT_NE(name, "unknown");
        names.insert(name);
    }
    EXPECT_EQ(names.size(), 4u);

    EXPECT_EQ(toString(EngineError::BackendNotBuilt), "BackendNotBuilt");
    EXPECT_EQ(toString(EngineError::BackendInitFailed), "BackendInitFailed");
    EXPECT_EQ(toString(EngineError::InvalidConfig), "InvalidConfig");
    EXPECT_EQ(toString(EngineError::NotOnMainThread), "NotOnMainThread");
}

TEST(EngineError, OutOfRangeValueIsUnknown) {
    EXPECT_EQ(toString(static_cast<EngineError>(99)), "unknown");
}

TEST(EngineError, ExpectedCarriesValueOrError) {
    const Expected<int> valueExpected{7};
    ASSERT_TRUE(valueExpected.has_value());
    EXPECT_EQ(*valueExpected, 7);

    const Expected<int> errorExpected{std::unexpected(EngineError::InvalidConfig)};
    ASSERT_FALSE(errorExpected.has_value());
    EXPECT_EQ(errorExpected.error(), EngineError::InvalidConfig);

    const Result defaultResult{};
    EXPECT_TRUE(defaultResult.has_value());

    const Result errorResult{std::unexpected(EngineError::BackendNotBuilt)};
    ASSERT_FALSE(errorResult.has_value());
    EXPECT_EQ(errorResult.error(), EngineError::BackendNotBuilt);
}

} // namespace
