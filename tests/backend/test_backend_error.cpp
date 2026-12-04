#include <gtest/gtest.h>

#include <expected>
#include <set>
#include <string_view>

#include "atugcc/backend/error.hpp"

namespace {

using atugcc::backend::BackendError;
using atugcc::backend::Expected;
using atugcc::backend::toString;

TEST(BackendError, EveryValueHasDistinctNonEmptyName) {
    constexpr BackendError kAllValues[] = {
        BackendError::BackendNotBuilt,
        BackendError::InvalidConfig,
        BackendError::ConnectFailed,
        BackendError::QueryFailed,
        BackendError::NullValue,
        BackendError::TypeMismatch,
        BackendError::NoSuchColumn,
    };

    std::set<std::string_view> names;
    for (const auto value : kAllValues) {
        const auto name = toString(value);
        EXPECT_FALSE(name.empty());
        EXPECT_NE(name, "unknown");
        names.insert(name);
    }
    EXPECT_EQ(names.size(), 7u);

    EXPECT_EQ(toString(BackendError::BackendNotBuilt), "BackendNotBuilt");
    EXPECT_EQ(toString(BackendError::InvalidConfig), "InvalidConfig");
    EXPECT_EQ(toString(BackendError::ConnectFailed), "ConnectFailed");
    EXPECT_EQ(toString(BackendError::QueryFailed), "QueryFailed");
    EXPECT_EQ(toString(BackendError::NullValue), "NullValue");
    EXPECT_EQ(toString(BackendError::TypeMismatch), "TypeMismatch");
    EXPECT_EQ(toString(BackendError::NoSuchColumn), "NoSuchColumn");
}

TEST(BackendError, OutOfRangeValueIsUnknown) {
    EXPECT_EQ(toString(static_cast<BackendError>(99)), "unknown");
}

TEST(BackendError, ExpectedCarriesValueOrError) {
    const Expected<int> valueExpected{7};
    ASSERT_TRUE(valueExpected.has_value());
    EXPECT_EQ(*valueExpected, 7);

    const Expected<int> errorExpected{std::unexpected(BackendError::InvalidConfig)};
    ASSERT_FALSE(errorExpected.has_value());
    EXPECT_EQ(errorExpected.error(), BackendError::InvalidConfig);
}

} // namespace
