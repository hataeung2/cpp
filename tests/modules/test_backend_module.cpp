// Verifies public backend API usage via import atugcc.backend (spec 030-01 AC-7, impl.md §5a rule 19).
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

import atugcc.backend;

namespace {

atugcc::backend::Expected<int> makeBackendValue(int input) {
    if (input > 0) {
        return input;
    }
    return std::unexpected(atugcc::backend::BackendError::InvalidConfig);
}

TEST(BackendModule, ErrorAndExpectedThroughModule) {
    const auto validResult = makeBackendValue(42);
    ASSERT_TRUE(validResult.has_value());
    EXPECT_EQ(*validResult, 42);

    const auto errorResult = makeBackendValue(-1);
    ASSERT_FALSE(errorResult.has_value());
    EXPECT_EQ(errorResult.error(), atugcc::backend::BackendError::InvalidConfig);

    EXPECT_EQ(atugcc::backend::toString(atugcc::backend::BackendError::BackendNotBuilt), "BackendNotBuilt");
    EXPECT_EQ(atugcc::backend::toString(atugcc::backend::BackendError::ConnectFailed), "ConnectFailed");
    EXPECT_EQ(atugcc::backend::toString(atugcc::backend::BackendError::QueryFailed), "QueryFailed");
    EXPECT_EQ(atugcc::backend::toString(atugcc::backend::BackendError::NullValue), "NullValue");
    EXPECT_EQ(atugcc::backend::toString(atugcc::backend::BackendError::TypeMismatch), "TypeMismatch");
    EXPECT_EQ(atugcc::backend::toString(atugcc::backend::BackendError::NoSuchColumn), "NoSuchColumn");
}

TEST(BackendModule, DatabaseAndScriptThroughModule) {
    const auto backends = atugcc::backend::Database::availableBackends();
    EXPECT_NE(std::ranges::find(backends, atugcc::backend::DatabaseBackend::Scripted), backends.end());

    atugcc::backend::DatabaseScript script;
    const atugcc::backend::Param idParam{42};
    EXPECT_EQ(idParam.text(), std::optional<std::string>{"42"});

    atugcc::backend::QueryResult expectedResult{
        .columns = {"id", "name"},
        .rows = {atugcc::backend::Row{{"42", "alice"}}},
    };
    script.expectQuery("SELECT id, name FROM users WHERE id = $1", {idParam}, expectedResult);
    script.expectExecute("UPDATE users SET active = $1 WHERE id = $2", {true, 42}, 1);
    script.expectFailure(atugcc::backend::StatementKind::Query, "SELECT missing", {});

    const atugcc::backend::DatabaseConfig config{
        .backend = atugcc::backend::DatabaseBackend::Scripted,
        .connection = "scripted://module-test",
        .script = &script,
        .logger = nullptr,
    };
    auto db = atugcc::backend::Database::create(config);
    ASSERT_TRUE(db.has_value());

    const auto queryResult = db->query("SELECT id, name FROM users WHERE id = $1", {42});
    ASSERT_TRUE(queryResult.has_value());
    EXPECT_EQ(queryResult->columns, (std::vector<std::string>{"id", "name"}));
    ASSERT_EQ(queryResult->rows.size(), 1u);
    EXPECT_EQ(queryResult->column("id"), std::optional<std::size_t>{0u});
    EXPECT_EQ(queryResult->column("name"), std::optional<std::size_t>{1u});
    EXPECT_EQ(queryResult->column("missing"), std::nullopt);

    const auto& row = queryResult->rows.front();
    EXPECT_EQ(row.size(), 2u);
    const auto idValue = row.get<int>(0);
    ASSERT_TRUE(idValue.has_value());
    EXPECT_EQ(*idValue, 42);
    const auto nameValue = row.get<std::string>(1);
    ASSERT_TRUE(nameValue.has_value());
    EXPECT_EQ(*nameValue, "alice");

    const auto affected = db->execute("UPDATE users SET active = $1 WHERE id = $2", {true, 42});
    ASSERT_TRUE(affected.has_value());
    EXPECT_EQ(*affected, 1u);

    const auto failed = db->query("SELECT missing", {});
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), atugcc::backend::BackendError::QueryFailed);

    const std::vector<atugcc::backend::ReceivedStatement> recorded = script.received();
    ASSERT_EQ(recorded.size(), 3u);
    EXPECT_EQ(recorded[0].kind, atugcc::backend::StatementKind::Query);
    EXPECT_EQ(recorded[0].sql, "SELECT id, name FROM users WHERE id = $1");
    EXPECT_EQ(recorded[0].params, (std::vector<std::optional<std::string>>{"42"}));
    EXPECT_TRUE(recorded[0].matched);
    EXPECT_EQ(atugcc::backend::toString(recorded[0]), "query(\"SELECT id, name FROM users WHERE id = $1\", [\"42\"])");

    EXPECT_EQ(recorded[1].kind, atugcc::backend::StatementKind::Execute);
    EXPECT_TRUE(recorded[1].matched);
    // expectFailure answered it: matched, and the answer is QueryFailed (plan D5)
    EXPECT_TRUE(recorded[2].matched);

    script.clear();
    EXPECT_TRUE(script.received().empty());
}

} // namespace
