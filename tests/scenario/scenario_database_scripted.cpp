/**
 * @file scenario_database_scripted.cpp
 * @brief Scenario test: scripted database user flow (spec 030-01 Assumption 14, AC-2).
 *
 * Exercises the public atugcc::backend::Database and DatabaseScript APIs end-to-end:
 * script expectations -> create Database -> query rows and convert columns ->
 * parameterized lookup -> execute insert -> unscripted QueryFailed -> verify received log.
 */

#include "scenario.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "atugcc/backend/database.hpp"
#include "atugcc/backend/database_script.hpp"
#include "atugcc/backend/error.hpp"

namespace backend = atugcc::backend;

TEST(DatabaseScripted, ListUsersAndHandleFailures) {
    atugcc::test::Scenario s;

    backend::DatabaseScript script;
    std::optional<backend::Database> db;

    s.step("script user queries and insert", [&] {
        script.expectQuery(
            "SELECT user_id, user_name FROM userinfo",
            {},
            backend::QueryResult{
                .columns = {"user_id", "user_name"},
                .rows = {
                    backend::Row({"1", "Alice"}),
                    backend::Row({"2", "Bob"}),
                },
            });
        script.expectQuery(
            "SELECT user_id, user_name FROM userinfo WHERE user_id = $1",
            {2},
            backend::QueryResult{
                .columns = {"user_id", "user_name"},
                .rows = {
                    backend::Row({"2", "Bob"}),
                },
            });
        script.expectExecute(
            "INSERT INTO userinfo (user_id, user_name) VALUES ($1, $2)",
            {3, "Charlie"},
            1);
    });

    s.step("create scripted database", [&] {
        backend::DatabaseConfig config;
        config.backend = backend::DatabaseBackend::Scripted;
        config.script = &script;

        auto created = backend::Database::create(config);
        ASSERT_TRUE(created.has_value()) << backend::toString(created.error());
        db.emplace(std::move(*created));
    });

    s.step("query user list and format lines", [&] {
        ASSERT_TRUE(db.has_value());
        const auto result = db->query("SELECT user_id, user_name FROM userinfo");
        ASSERT_TRUE(result.has_value()) << backend::toString(result.error());

        const auto id_col = result->column("user_id");
        const auto name_col = result->column("user_name");
        ASSERT_TRUE(id_col.has_value());
        ASSERT_TRUE(name_col.has_value());

        std::vector<std::string> lines;
        lines.reserve(result->rows.size());
        for (const auto& row : result->rows) {
            const auto id = row.get<int>(*id_col);
            const auto name = row.get<std::string>(*name_col);
            ASSERT_TRUE(id.has_value()) << backend::toString(id.error());
            ASSERT_TRUE(name.has_value()) << backend::toString(name.error());
            lines.push_back(std::format("User ID: {}, User Name: {}", *id, *name));
        }

        const std::vector<std::string> expected_lines = {
            "User ID: 1, User Name: Alice",
            "User ID: 2, User Name: Bob",
        };
        EXPECT_EQ(lines, expected_lines);
    });

    s.step("look up one user with $1 parameter", [&] {
        ASSERT_TRUE(db.has_value());
        const auto result = db->query(
            "SELECT user_id, user_name FROM userinfo WHERE user_id = $1", {2});
        ASSERT_TRUE(result.has_value()) << backend::toString(result.error());
        ASSERT_EQ(result->rows.size(), 1U);

        const auto id_col = result->column("user_id");
        const auto name_col = result->column("user_name");
        ASSERT_TRUE(id_col.has_value());
        ASSERT_TRUE(name_col.has_value());

        const auto id = result->rows[0].get<int>(*id_col);
        const auto name = result->rows[0].get<std::string>(*name_col);
        ASSERT_TRUE(id.has_value()) << backend::toString(id.error());
        ASSERT_TRUE(name.has_value()) << backend::toString(name.error());
        EXPECT_EQ(*id, 2);
        EXPECT_EQ(*name, "Bob");
    });

    s.step("insert a user with execute", [&] {
        ASSERT_TRUE(db.has_value());
        const auto affected = db->execute(
            "INSERT INTO userinfo (user_id, user_name) VALUES ($1, $2)", {3, "Charlie"});
        ASSERT_TRUE(affected.has_value()) << backend::toString(affected.error());
        EXPECT_EQ(*affected, 1U);
    });

    s.step("unscripted statement fails with QueryFailed and flow continues", [&] {
        ASSERT_TRUE(db.has_value());
        const auto failed = db->query("SELECT user_name FROM missing_table");
        ASSERT_FALSE(failed.has_value());
        EXPECT_EQ(failed.error(), backend::BackendError::QueryFailed);
    });

    s.step("compare received statements rendered with toString", [&] {
        const auto recorded = script.received();
        std::vector<std::string> rendered;
        rendered.reserve(recorded.size());
        for (const auto& stmt : recorded) {
            rendered.push_back(backend::toString(stmt));
        }

        const std::vector<std::string> expected_rendered = {
            R"sql(query("SELECT user_id, user_name FROM userinfo", []))sql",
            R"sql(query("SELECT user_id, user_name FROM userinfo WHERE user_id = $1", ["2"]))sql",
            R"sql(execute("INSERT INTO userinfo (user_id, user_name) VALUES ($1, $2)", ["3", "Charlie"]))sql",
            R"sql(query("SELECT user_name FROM missing_table", []) -> unmatched)sql",
        };
        EXPECT_EQ(rendered, expected_rendered);
    });
}
