#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <latch>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "atugcc/backend/database.hpp"
#include "atugcc/backend/error.hpp"
#include "pg_test_connection.hpp"

namespace {

using atugcc::backend::BackendError;
using atugcc::backend::Database;
using atugcc::backend::DatabaseBackend;
using atugcc::backend::toString;

[[nodiscard]] bool hasPostgresBackend() {
    const auto backends = Database::availableBackends();
    return std::ranges::find(backends, DatabaseBackend::Postgres) != backends.end();
}

void openTestDatabase(std::optional<Database>& db) {
    if (!hasPostgresBackend()) {
        GTEST_SKIP() << "postgres backend not built";
    }
    const auto connection =
        atugcc::backend::test::testPgConnection();
    if (!connection) {
        GTEST_SKIP() << "set ATUGCC_TEST_PG_CONNECTION to run the Postgres tests";
    }
    auto created = Database::create({
        .backend = DatabaseBackend::Postgres,
        .connection = *connection,
    });
    ASSERT_TRUE(created.has_value()) << toString(created.error());
    db.emplace(std::move(*created));
}

TEST(PostgresDatabase, BadConninfoReturnsConnectFailed) {
    if (!hasPostgresBackend()) {
        GTEST_SKIP() << "postgres backend not built";
    }

    const auto db = Database::create({
        .backend = DatabaseBackend::Postgres,
        .connection = "host=127.0.0.1 port=1 connect_timeout=2",
    });
    ASSERT_FALSE(db.has_value());
    EXPECT_EQ(db.error(), BackendError::ConnectFailed);
}

TEST(PostgresDatabase, ConcurrentQueriesOnOneDatabase) {
    std::optional<Database> db;
    openTestDatabase(db);
    if (!db.has_value()) {
        return;
    }

    constexpr int kThreads = 8;
    constexpr int kQueriesPerThread = 50;
    std::latch startGate(kThreads);
    std::vector<int> mismatchCounts(kThreads, 0);

    {
        std::vector<std::jthread> threads;
        threads.reserve(kThreads);
        for (int t = 0; t < kThreads; ++t) {
            threads.emplace_back([&, t] {
                startGate.arrive_and_wait();
                for (int i = 0; i < kQueriesPerThread; ++i) {
                    const int expected = t * 1000 + i;
                    const auto res = db->query("SELECT $1::int AS v", {expected});
                    if (!res.has_value() || res->rows.size() != 1u) {
                        ++mismatchCounts[static_cast<std::size_t>(t)];
                        continue;
                    }
                    const auto value = res->rows[0].get<int>(0);
                    if (!value.has_value() || *value != expected) {
                        ++mismatchCounts[static_cast<std::size_t>(t)];
                    }
                }
            });
        }
    }

    for (int t = 0; t < kThreads; ++t) {
        EXPECT_EQ(mismatchCounts[static_cast<std::size_t>(t)], 0) << "thread " << t;
    }
}

TEST(PostgresDatabase, ExecuteReportsAffectedRows) {
    std::optional<Database> db;
    openTestDatabase(db);
    if (!db.has_value()) {
        return;
    }

    const auto createTable = db->execute("CREATE TEMP TABLE atugcc_pg (id int, name text)");
    ASSERT_TRUE(createTable.has_value()) << toString(createTable.error());

    const auto inserted = db->execute(
        "INSERT INTO atugcc_pg VALUES ($1, $2), ($3, $4)",
        {1, "a", 2, nullptr});
    ASSERT_TRUE(inserted.has_value()) << toString(inserted.error());
    EXPECT_EQ(*inserted, std::uint64_t{2});

    const auto selected = db->query("SELECT id, name FROM atugcc_pg ORDER BY id");
    ASSERT_TRUE(selected.has_value()) << toString(selected.error());
    ASSERT_EQ(selected->rows.size(), 2u);

    const auto row0Id = selected->rows[0].get<int>(0);
    ASSERT_TRUE(row0Id.has_value()) << toString(row0Id.error());
    EXPECT_EQ(*row0Id, 1);

    const auto row0Name = selected->rows[0].get<std::optional<std::string>>(1);
    ASSERT_TRUE(row0Name.has_value()) << toString(row0Name.error());
    EXPECT_EQ(*row0Name, std::optional<std::string>{"a"});

    const auto row1Id = selected->rows[1].get<int>(0);
    ASSERT_TRUE(row1Id.has_value()) << toString(row1Id.error());
    EXPECT_EQ(*row1Id, 2);

    const auto row1Name = selected->rows[1].get<std::optional<std::string>>(1);
    ASSERT_TRUE(row1Name.has_value()) << toString(row1Name.error());
    EXPECT_EQ(*row1Name, std::nullopt);

    const auto deleted = db->execute("DELETE FROM atugcc_pg WHERE id = $1", {1});
    ASSERT_TRUE(deleted.has_value()) << toString(deleted.error());
    EXPECT_EQ(*deleted, std::uint64_t{1});
}

TEST(PostgresDatabase, QueryErrorsAreQueryFailedAndConnectionStaysUsable) {
    std::optional<Database> db;
    openTestDatabase(db);
    if (!db.has_value()) {
        return;
    }

    const auto failed = db->query("SELECT * FROM atugcc_no_such_table");
    ASSERT_FALSE(failed.has_value());
    EXPECT_EQ(failed.error(), BackendError::QueryFailed);

    const auto recovered = db->query("SELECT 1");
    ASSERT_TRUE(recovered.has_value()) << toString(recovered.error());
    ASSERT_EQ(recovered->rows.size(), 1u);

    const auto val = recovered->rows[0].get<int>(0);
    ASSERT_TRUE(val.has_value()) << toString(val.error());
    EXPECT_EQ(*val, 1);
}

TEST(PostgresDatabase, UnicodeTextRoundTrips) {
    std::optional<Database> db;
    openTestDatabase(db);
    if (!db.has_value()) {
        return;
    }

    const std::string expected = "한글 ✓";
    const auto result = db->query("SELECT $1::text AS t", {expected});
    ASSERT_TRUE(result.has_value()) << toString(result.error());
    ASSERT_EQ(result->rows.size(), 1u);

    const auto actual = result->rows[0].get<std::string>(0);
    ASSERT_TRUE(actual.has_value()) << toString(actual.error());
    EXPECT_EQ(*actual, expected);
}

} // namespace
