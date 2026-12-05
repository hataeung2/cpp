#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "atugcc/backend/database.hpp"
#include "atugcc/backend/database_script.hpp"
#include "atugcc/backend/error.hpp"
#include "pg_test_connection.hpp"

namespace {

using atugcc::backend::BackendError;
using atugcc::backend::Database;
using atugcc::backend::DatabaseBackend;
using atugcc::backend::DatabaseConfig;
using atugcc::backend::DatabaseScript;
using atugcc::backend::QueryResult;
using atugcc::backend::Row;
using atugcc::backend::StatementKind;
using atugcc::backend::toString;

[[nodiscard]] std::string_view backendName(DatabaseBackend backend) noexcept {
    switch (backend) {
        case DatabaseBackend::Scripted:
            return "Scripted";
        case DatabaseBackend::Postgres:
            return "Postgres";
    }
    return "Unknown";
}

class DatabaseConformance : public testing::TestWithParam<DatabaseBackend> {
protected:
    void SetUp() override {
        openDatabase();
    }

    void fillScript() {
        script_.expectQuery(
            "SELECT 1 AS one",
            {},
            QueryResult{
                .columns = {"one"},
                .rows = {Row({std::optional<std::string>{"1"}})},
            });
        script_.expectQuery(
            "SELECT $1::int + 1 AS n",
            {41},
            QueryResult{
                .columns = {"n"},
                .rows = {Row({std::optional<std::string>{"42"}})},
            });
        script_.expectQuery(
            "SELECT NULL::text AS v",
            {},
            QueryResult{
                .columns = {"v"},
                .rows = {Row({std::optional<std::string>{std::nullopt}})},
            });
        script_.expectFailure(StatementKind::Query, "SELEC 1", {});
        script_.expectExecute("UPDATE atugcc_conformance SET value = 0 WHERE false", {}, 0);
    }

    void openDatabase() {
        switch (GetParam()) {
            case DatabaseBackend::Scripted: {
                fillScript();
                DatabaseConfig config;
                config.backend = DatabaseBackend::Scripted;
                config.script = &script_;
                auto created = Database::create(config);
                ASSERT_TRUE(created.has_value()) << toString(created.error());
                db_.emplace(std::move(*created));
                return;
            }
            case DatabaseBackend::Postgres: {
                // Opt-in real server (spec 030-02 Assumption 7): libpq conninfo or URI.
                const auto connection =
                    atugcc::backend::test::testPgConnection();
                if (!connection) {
                    GTEST_SKIP() << "set ATUGCC_TEST_PG_CONNECTION to run the Postgres conformance tests";
                }
                DatabaseConfig config;
                config.backend = DatabaseBackend::Postgres;
                config.connection = *connection;
                auto created = Database::create(config);
                ASSERT_TRUE(created.has_value()) << toString(created.error());
                db_.emplace(std::move(*created));
                // A session table: the server drops it when the connection closes (spec 030-02
                // History), so the tests leave nothing in the user's database.
                const auto table = db_->execute("CREATE TEMP TABLE atugcc_conformance (value int)");
                ASSERT_TRUE(table.has_value()) << toString(table.error());
                return;
            }
        }
        FAIL() << "Unhandled DatabaseBackend value";
    }

    DatabaseScript script_;
    std::optional<Database> db_;
};

TEST_P(DatabaseConformance, SelectLiteralReturnsOneColumnAndOneRow) {
    const auto result = db_->query("SELECT 1 AS one");
    ASSERT_TRUE(result.has_value()) << toString(result.error());
    ASSERT_EQ(result->columns.size(), 1u);
    EXPECT_EQ(result->columns[0], "one");
    EXPECT_EQ(result->column("one"), std::optional<std::size_t>{0});
    ASSERT_EQ(result->rows.size(), 1u);

    const auto value = result->rows[0].get<int>(0);
    ASSERT_TRUE(value.has_value()) << toString(value.error());
    EXPECT_EQ(*value, 1);
}

TEST_P(DatabaseConformance, ParameterizedQuerySubstitutesAndComputes) {
    const auto result = db_->query("SELECT $1::int + 1 AS n", {41});
    ASSERT_TRUE(result.has_value()) << toString(result.error());
    ASSERT_EQ(result->columns.size(), 1u);
    EXPECT_EQ(result->columns[0], "n");
    ASSERT_EQ(result->rows.size(), 1u);

    const auto value = result->rows[0].get<int>(0);
    ASSERT_TRUE(value.has_value()) << toString(value.error());
    EXPECT_EQ(*value, 42);
}

TEST_P(DatabaseConformance, NullColumnReturnsNulloptAndNullValue) {
    const auto result = db_->query("SELECT NULL::text AS v");
    ASSERT_TRUE(result.has_value()) << toString(result.error());
    ASSERT_EQ(result->columns.size(), 1u);
    EXPECT_EQ(result->columns[0], "v");
    ASSERT_EQ(result->rows.size(), 1u);

    const auto optionalValue = result->rows[0].get<std::optional<std::string>>(0);
    ASSERT_TRUE(optionalValue.has_value()) << toString(optionalValue.error());
    EXPECT_FALSE(optionalValue->has_value());

    const auto requiredValue = result->rows[0].get<std::string>(0);
    ASSERT_FALSE(requiredValue.has_value());
    EXPECT_EQ(requiredValue.error(), BackendError::NullValue);
}

TEST_P(DatabaseConformance, InvalidStatementReturnsQueryFailed) {
    const auto result = db_->query("SELEC 1");
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BackendError::QueryFailed);
}

TEST_P(DatabaseConformance, ExecuteWithNoMatchingRowsReturnsZero) {
    const auto affected = db_->execute("UPDATE atugcc_conformance SET value = 0 WHERE false");
    ASSERT_TRUE(affected.has_value()) << toString(affected.error());
    EXPECT_EQ(*affected, std::uint64_t{0});
}

INSTANTIATE_TEST_SUITE_P(
    Backends,
    DatabaseConformance,
    testing::ValuesIn(Database::availableBackends()),
    [](const testing::TestParamInfo<DatabaseBackend>& info) {
        return std::string(backendName(info.param));
    });

} // namespace
