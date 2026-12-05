#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <latch>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "atugcc/backend/database.hpp"
#include "atugcc/backend/database_script.hpp"
#include "atugcc/backend/error.hpp"

namespace {

using atugcc::backend::BackendError;
using atugcc::backend::Database;
using atugcc::backend::DatabaseBackend;
using atugcc::backend::DatabaseScript;
using atugcc::backend::Param;
using atugcc::backend::QueryResult;
using atugcc::backend::ReceivedStatement;
using atugcc::backend::Row;
using atugcc::backend::StatementKind;
using atugcc::backend::toString;

// AC-4, plan D3: a character or a pointer other than a C string is not a parameter.
static_assert(!std::constructible_from<Param, char>);
static_assert(!std::constructible_from<Param, signed char>);
static_assert(!std::constructible_from<Param, unsigned char>);
static_assert(!std::constructible_from<Param, wchar_t>);
static_assert(!std::constructible_from<Param, char8_t>);
static_assert(!std::constructible_from<Param, char16_t>);
static_assert(!std::constructible_from<Param, char32_t>);
static_assert(!std::constructible_from<Param, int*>);
static_assert(!std::constructible_from<Param, const void*>);
static_assert(std::constructible_from<Param, const char*>);
// Plan D1: Row::get is the only access; there is no operator[].
template <typename T>
concept HasSubscript = requires(const T& value) { value[0]; };
static_assert(!HasSubscript<Row>);

TEST(Database, CreateWithScriptedSucceeds) {
    DatabaseScript script;
    const auto db = Database::create({
        .backend = DatabaseBackend::Scripted,
        .script = &script,
    });
    EXPECT_TRUE(db.has_value());
}

TEST(Database, CreateScriptedWithoutScriptFailsInvalidConfig) {
    const auto db = Database::create({
        .backend = DatabaseBackend::Scripted,
        .script = nullptr,
    });
    ASSERT_FALSE(db.has_value());
    EXPECT_EQ(db.error(), BackendError::InvalidConfig);
}

// Holds in every build (spec 030-02): Postgres is listed exactly when create() does not answer
// BackendNotBuilt. An unreachable server keeps the built case fast and server-free.
TEST(Database, PostgresIsListedExactlyWhenBuilt) {
    const auto backends = Database::availableBackends();
    const bool listed = std::ranges::find(backends, DatabaseBackend::Postgres) != backends.end();

    const auto db = Database::create({
        .backend = DatabaseBackend::Postgres,
        .connection = "host=127.0.0.1 port=1 connect_timeout=2",
    });
    ASSERT_FALSE(db.has_value());
    EXPECT_EQ(db.error(), listed ? BackendError::ConnectFailed : BackendError::BackendNotBuilt);
}

TEST(Database, AvailableBackendsListScriptedFirstAndEachOnce) {
    const auto backends = Database::availableBackends();
    ASSERT_FALSE(backends.empty());
    EXPECT_EQ(backends.front(), DatabaseBackend::Scripted);
    EXPECT_EQ(std::ranges::count(backends, DatabaseBackend::Scripted), 1);
    EXPECT_LE(std::ranges::count(backends, DatabaseBackend::Postgres), 1);
}

TEST(Database, MovedFromReturnsConnectFailed) {
    DatabaseScript script;
    script.expectQuery("SELECT 1", {}, QueryResult{.columns = {"c"}, .rows = {Row({"1"})}});
    script.expectExecute("DELETE FROM t", {}, 1);

    auto created = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    ASSERT_TRUE(created.has_value());

    Database movedFrom = std::move(*created);
    Database movedTo = std::move(movedFrom);

    const auto q = movedFrom.query("SELECT 1");
    ASSERT_FALSE(q.has_value());
    EXPECT_EQ(q.error(), BackendError::ConnectFailed);

    const auto e = movedFrom.execute("DELETE FROM t");
    ASSERT_FALSE(e.has_value());
    EXPECT_EQ(e.error(), BackendError::ConnectFailed);

    const auto ok = movedTo.query("SELECT 1");
    EXPECT_TRUE(ok.has_value());
}

TEST(Database, MoveAssignedFromReturnsConnectFailed) {
    DatabaseScript script;
    script.expectQuery("SELECT 1", {}, QueryResult{.columns = {"c"}, .rows = {Row({"1"})}});

    auto first = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    auto second = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    ASSERT_TRUE(first.has_value());
    ASSERT_TRUE(second.has_value());

    *second = std::move(*first);

    const auto fromSource = first->query("SELECT 1");
    ASSERT_FALSE(fromSource.has_value());
    EXPECT_EQ(fromSource.error(), BackendError::ConnectFailed);
    EXPECT_TRUE(second->query("SELECT 1").has_value());
}

TEST(Database, ConcurrentQueriesOnOneDatabase) {
    DatabaseScript script;
    const QueryResult expected{
        .columns = {"id", "name"},
        .rows = {Row({"42", "alice"})},
    };
    script.expectQuery("SELECT id, name FROM users WHERE id = $1", {42}, expected);

    auto db = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    ASSERT_TRUE(db.has_value());

    constexpr int kThreads = 8;
    constexpr int kQueriesPerThread = 200;
    std::latch startGate(kThreads);
    std::vector<int> matchedCounts(kThreads, 0);

    {
        std::vector<std::jthread> threads;
        threads.reserve(kThreads);
        for (int t = 0; t < kThreads; ++t) {
            threads.emplace_back([&, t] {
                startGate.arrive_and_wait();
                for (int i = 0; i < kQueriesPerThread; ++i) {
                    const auto res = db->query("SELECT id, name FROM users WHERE id = $1", {42});
                    if (res.has_value() && *res == expected) {
                        ++matchedCounts[static_cast<std::size_t>(t)];
                    }
                }
            });
        }
    }

    for (int t = 0; t < kThreads; ++t) {
        EXPECT_EQ(matchedCounts[static_cast<std::size_t>(t)], kQueriesPerThread);
    }
    EXPECT_EQ(script.received().size(), static_cast<std::size_t>(kThreads * kQueriesPerThread));
}

TEST(Database, TwoDatabasesSharingOneScriptFromTwoThreads) {
    DatabaseScript script;
    const QueryResult expected{
        .columns = {"v"},
        .rows = {Row({"ok"})},
    };
    script.expectQuery("SELECT v", {1}, expected);
    script.expectExecute("UPDATE t SET v = $1", {2}, 5);

    auto db1 = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    auto db2 = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    ASSERT_TRUE(db1.has_value());
    ASSERT_TRUE(db2.has_value());

    constexpr int kIterations = 100;
    std::latch startGate(3);
    int db1Ok = 0;
    int db2Ok = 0;
    std::size_t largestSeen = 0;
    std::atomic<int> writersDone{0};

    {
        std::jthread t1([&] {
            startGate.arrive_and_wait();
            for (int i = 0; i < kIterations; ++i) {
                const auto res = db1->query("SELECT v", {1});
                if (res.has_value() && *res == expected) {
                    ++db1Ok;
                }
            }
            writersDone.fetch_add(1);
        });
        std::jthread t2([&] {
            startGate.arrive_and_wait();
            for (int i = 0; i < kIterations; ++i) {
                const auto res = db2->execute("UPDATE t SET v = $1", {2});
                if (res.has_value() && *res == 5u) {
                    ++db2Ok;
                }
            }
            writersDone.fetch_add(1);
        });
        // Plan D5: a reader may call received() while other threads answer; it reads until both
        // writers are done, so the reads overlap the answers (TSan checks the locking).
        std::jthread reader([&] {
            startGate.arrive_and_wait();
            while (writersDone.load() < 2) {
                const std::size_t seen = script.received().size();
                if (seen > largestSeen) {
                    largestSeen = seen;
                }
            }
        });
    }

    EXPECT_EQ(db1Ok, kIterations);
    EXPECT_EQ(db2Ok, kIterations);
    EXPECT_EQ(script.received().size(), static_cast<std::size_t>(2 * kIterations));
    EXPECT_LE(largestSeen, static_cast<std::size_t>(2 * kIterations));
}

TEST(DatabaseScript, ExpectQueryAndExecuteAndUnmatched) {
    DatabaseScript script;
    const QueryResult expected{
        .columns = {"id", "name"},
        .rows = {Row({"42", "alice"})},
    };
    script.expectQuery("SELECT id, name FROM users WHERE id = $1", {42}, expected);
    script.expectExecute("DELETE FROM users WHERE id = $1", {42}, 1);

    auto db = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    ASSERT_TRUE(db.has_value());

    const auto qOk = db->query("SELECT id, name FROM users WHERE id = $1", {42});
    ASSERT_TRUE(qOk.has_value());
    EXPECT_EQ(*qOk, expected);

    const auto eOk = db->execute("DELETE FROM users WHERE id = $1", {42});
    ASSERT_TRUE(eOk.has_value());
    EXPECT_EQ(*eOk, 1u);

    const auto qMissing = db->query("SELECT 1", {});
    ASSERT_FALSE(qMissing.has_value());
    EXPECT_EQ(qMissing.error(), BackendError::QueryFailed);

    const auto eMissing = db->execute("DELETE FROM t", {nullptr});
    ASSERT_FALSE(eMissing.has_value());
    EXPECT_EQ(eMissing.error(), BackendError::QueryFailed);

    const auto log = script.received();
    ASSERT_EQ(log.size(), 4u);
    EXPECT_EQ(log[0].kind, StatementKind::Query);
    EXPECT_TRUE(log[0].matched);
    EXPECT_EQ(log[1].kind, StatementKind::Execute);
    EXPECT_TRUE(log[1].matched);
    EXPECT_EQ(log[2].kind, StatementKind::Query);
    EXPECT_FALSE(log[2].matched);
    EXPECT_EQ(log[3].kind, StatementKind::Execute);
    EXPECT_FALSE(log[3].matched);
}

TEST(DatabaseScript, ExpectFailureReturnsQueryFailedWithMatchedTrue) {
    DatabaseScript script;
    script.expectFailure(StatementKind::Query, "SELECT * FROM broken", {});
    script.expectFailure(StatementKind::Execute, "INSERT INTO locked VALUES ($1)", {7});

    auto db = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    ASSERT_TRUE(db.has_value());

    const auto q = db->query("SELECT * FROM broken");
    ASSERT_FALSE(q.has_value());
    EXPECT_EQ(q.error(), BackendError::QueryFailed);

    const auto e = db->execute("INSERT INTO locked VALUES ($1)", {7});
    ASSERT_FALSE(e.has_value());
    EXPECT_EQ(e.error(), BackendError::QueryFailed);

    const auto log = script.received();
    ASSERT_EQ(log.size(), 2u);
    EXPECT_EQ(log[0].kind, StatementKind::Query);
    EXPECT_TRUE(log[0].matched);
    EXPECT_EQ(log[1].kind, StatementKind::Execute);
    EXPECT_TRUE(log[1].matched);
}

TEST(DatabaseScript, QueryExpectationDoesNotAnswerExecute) {
    DatabaseScript script;
    script.expectQuery("SELECT 1", {}, QueryResult{.columns = {"c"}, .rows = {Row({"1"})}});

    auto db = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    ASSERT_TRUE(db.has_value());

    const auto e = db->execute("SELECT 1");
    ASSERT_FALSE(e.has_value());
    EXPECT_EQ(e.error(), BackendError::QueryFailed);

    const auto log = script.received();
    ASSERT_EQ(log.size(), 1u);
    EXPECT_EQ(log[0].kind, StatementKind::Execute);
    EXPECT_FALSE(log[0].matched);
}

TEST(DatabaseScript, FirstMatchingExpectationWins) {
    DatabaseScript script;
    const QueryResult first{.columns = {"v"}, .rows = {Row({"first"})}};
    const QueryResult second{.columns = {"v"}, .rows = {Row({"second"})}};
    script.expectQuery("SELECT v", {1}, first);
    script.expectQuery("SELECT v", {1}, second);

    auto db = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    ASSERT_TRUE(db.has_value());

    const auto r1 = db->query("SELECT v", {1});
    ASSERT_TRUE(r1.has_value());
    EXPECT_EQ(*r1, first);

    const auto r2 = db->query("SELECT v", {1});
    ASSERT_TRUE(r2.has_value());
    EXPECT_EQ(*r2, first);
}

TEST(DatabaseScript, ParametersMatchByTextAndNullOnlyMatchesNull) {
    DatabaseScript script;
    const QueryResult intRes{.columns = {"k"}, .rows = {Row({"int"})}};
    const QueryResult nullRes{.columns = {"k"}, .rows = {Row({"null"})}};
    script.expectQuery("SELECT $1", {42}, intRes);
    script.expectQuery("SELECT $1", {nullptr}, nullRes);

    auto db = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    ASSERT_TRUE(db.has_value());

    const auto matchText = db->query("SELECT $1", {"42"});
    ASSERT_TRUE(matchText.has_value());
    EXPECT_EQ(*matchText, intRes);

    const auto mismatchInt = db->query("SELECT $1", {43});
    ASSERT_FALSE(mismatchInt.has_value());
    EXPECT_EQ(mismatchInt.error(), BackendError::QueryFailed);

    const auto matchNull = db->query("SELECT $1", {nullptr});
    ASSERT_TRUE(matchNull.has_value());
    EXPECT_EQ(*matchNull, nullRes);

    const auto textNullDoesNotMatchNull = db->query("SELECT $1", {"NULL"});
    ASSERT_FALSE(textNullDoesNotMatchNull.has_value());
    EXPECT_EQ(textNullDoesNotMatchNull.error(), BackendError::QueryFailed);
}

TEST(DatabaseScript, ToStringFormatsExactTextAndEscapesQuotesAndBackslashes) {
    const ReceivedStatement matchedQuery{
        .kind = StatementKind::Query,
        .sql = "SELECT name FROM users WHERE id = $1",
        .params = {std::string("42")},
        .matched = true,
    };
    EXPECT_EQ(toString(matchedQuery), R"(query("SELECT name FROM users WHERE id = $1", ["42"]))");

    const ReceivedStatement unmatchedExecute{
        .kind = StatementKind::Execute,
        .sql = "DELETE FROM t",
        .params = {std::nullopt},
        .matched = false,
    };
    EXPECT_EQ(toString(unmatchedExecute), R"(execute("DELETE FROM t", [NULL]) -> unmatched)");

    const ReceivedStatement escaped{
        .kind = StatementKind::Query,
        .sql = R"(SELECT "a\b")",
        .params = {std::string(R"(x"y\z)")},
        .matched = true,
    };
    EXPECT_EQ(toString(escaped), R"(query("SELECT \"a\\b\"", ["x\"y\\z"]))");
}

TEST(DatabaseScript, ClearEmptiesExpectationsAndReceived) {
    DatabaseScript script;
    script.expectQuery("SELECT 1", {}, QueryResult{.columns = {"c"}, .rows = {Row({"1"})}});

    auto db = Database::create({.backend = DatabaseBackend::Scripted, .script = &script});
    ASSERT_TRUE(db.has_value());

    ASSERT_TRUE(db->query("SELECT 1").has_value());
    ASSERT_EQ(script.received().size(), 1u);

    script.clear();
    EXPECT_TRUE(script.received().empty());

    const auto afterClear = db->query("SELECT 1");
    ASSERT_FALSE(afterClear.has_value());
    EXPECT_EQ(afterClear.error(), BackendError::QueryFailed);
    ASSERT_EQ(script.received().size(), 1u);
    EXPECT_FALSE(script.received()[0].matched);
}

TEST(DatabaseRow, TypedConversions) {
    const Row row({
        "42",
        "9223372036854775807",
        "1.5",
        "t",
        "f",
        "true",
        "false",
        "1",
        "0",
        "hello",
    });

    const auto i = row.get<int>(0);
    ASSERT_TRUE(i.has_value());
    EXPECT_EQ(*i, 42);

    const auto i64 = row.get<std::int64_t>(1);
    ASSERT_TRUE(i64.has_value());
    EXPECT_EQ(*i64, std::numeric_limits<std::int64_t>::max());

    const auto d = row.get<double>(2);
    ASSERT_TRUE(d.has_value());
    EXPECT_DOUBLE_EQ(*d, 1.5);

    const std::array<bool, 6> expectedBools{true, false, true, false, true, false};
    for (std::size_t idx = 0; idx < expectedBools.size(); ++idx) {
        const auto b = row.get<bool>(3 + idx);
        ASSERT_TRUE(b.has_value());
        EXPECT_EQ(*b, expectedBools[idx]);
    }

    const auto s = row.get<std::string>(9);
    ASSERT_TRUE(s.has_value());
    EXPECT_EQ(*s, "hello");
}

TEST(DatabaseRow, NullAndOptionalHandling) {
    const Row row({std::nullopt, "7"});

    const auto asInt = row.get<int>(0);
    ASSERT_FALSE(asInt.has_value());
    EXPECT_EQ(asInt.error(), BackendError::NullValue);

    const auto asString = row.get<std::string>(0);
    ASSERT_FALSE(asString.has_value());
    EXPECT_EQ(asString.error(), BackendError::NullValue);

    const auto optNull = row.get<std::optional<int>>(0);
    ASSERT_TRUE(optNull.has_value());
    EXPECT_EQ(*optNull, std::nullopt);

    const auto optVal = row.get<std::optional<int>>(1);
    ASSERT_TRUE(optVal.has_value());
    EXPECT_EQ(*optVal, 7);
}

TEST(DatabaseRow, TypeMismatchAndNoSuchColumn) {
    const Row row({"12x", "", " 1", "99999999999999999999", "yes"});

    for (std::size_t col = 0; col < 4; ++col) {
        const auto res = row.get<int>(col);
        ASSERT_FALSE(res.has_value());
        EXPECT_EQ(res.error(), BackendError::TypeMismatch);
    }

    const auto badBool = row.get<bool>(4);
    ASSERT_FALSE(badBool.has_value());
    EXPECT_EQ(badBool.error(), BackendError::TypeMismatch);

    const auto atSize = row.get<int>(row.size());
    ASSERT_FALSE(atSize.has_value());
    EXPECT_EQ(atSize.error(), BackendError::NoSuchColumn);

    const auto pastSize = row.get<std::optional<int>>(row.size() + 1);
    ASSERT_FALSE(pastSize.has_value());
    EXPECT_EQ(pastSize.error(), BackendError::NoSuchColumn);
}

TEST(DatabaseRow, TypeMismatchForFloatingInt64AndOptional) {
    const Row row({"abc", "1e999", "9223372036854775808", "x"});

    const auto notADouble = row.get<double>(0);
    ASSERT_FALSE(notADouble.has_value());
    EXPECT_EQ(notADouble.error(), BackendError::TypeMismatch);

    const auto tooLargeDouble = row.get<double>(1);
    ASSERT_FALSE(tooLargeDouble.has_value());
    EXPECT_EQ(tooLargeDouble.error(), BackendError::TypeMismatch);

    const auto int64Overflow = row.get<std::int64_t>(2);
    ASSERT_FALSE(int64Overflow.has_value());
    EXPECT_EQ(int64Overflow.error(), BackendError::TypeMismatch);

    // Bad text in an optional column is an error, not nullopt (plan D4).
    const auto optionalBad = row.get<std::optional<int>>(3);
    ASSERT_FALSE(optionalBad.has_value());
    EXPECT_EQ(optionalBad.error(), BackendError::TypeMismatch);
}

TEST(DatabaseRow, QueryResultColumnLookup) {
    const QueryResult result{
        .columns = {"id", "name", "email"},
        .rows = {},
    };
    EXPECT_EQ(result.column("id"), std::size_t{0});
    EXPECT_EQ(result.column("name"), std::size_t{1});
    EXPECT_EQ(result.column("email"), std::size_t{2});
    EXPECT_EQ(result.column("missing"), std::nullopt);
}

TEST(DatabaseParam, FormatsSupportedTypesAndNulls) {
    EXPECT_EQ(Param(42).text(), "42");
    EXPECT_EQ(Param(-7).text(), "-7");
    EXPECT_EQ(Param(std::numeric_limits<std::uint64_t>::max()).text(), "18446744073709551615");
    EXPECT_EQ(Param(1.5).text(), "1.5");
    // Shortest round-trip text (plan D3): 0.1 stays "0.1", not 0.10000000000000001.
    EXPECT_EQ(Param(0.1).text(), "0.1");
    EXPECT_EQ(Param(true).text(), "true");
    EXPECT_EQ(Param(false).text(), "false");
    EXPECT_EQ(Param("abc").text(), "abc");
    EXPECT_EQ(Param(std::string("def")).text(), "def");
    EXPECT_EQ(Param(std::string_view("ghi")).text(), "ghi");
    EXPECT_EQ(Param(nullptr).text(), std::nullopt);

    const char* const nullCstr = nullptr;
    EXPECT_EQ(Param(nullCstr).text(), std::nullopt);
}

} // namespace
