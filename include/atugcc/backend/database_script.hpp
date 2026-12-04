#pragma once

// Scripted expectations and recorded statements for the scripted database backend (spec 030-01).

#include <cstdint>
#include <initializer_list>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "atugcc/backend/database.hpp"
#include "atugcc/backend/error.hpp"
#include "atugcc/core/pass_key.hpp"

namespace atugcc::backend {

namespace detail {
struct BackendAccess;
} // namespace detail

enum class StatementKind {
    Query,
    Execute,
};

struct ReceivedStatement {
    StatementKind kind = StatementKind::Query;
    std::string sql{};
    std::vector<std::optional<std::string>> params{};
    bool matched = false;

    friend bool operator==(const ReceivedStatement&, const ReceivedStatement&) = default;
};

[[nodiscard]] std::string toString(const ReceivedStatement& statement);

// Scripted expectations and call record for DatabaseBackend::Scripted (spec 030-01).
// Thread-safe: every member function locks an internal mutex so multiple Databases or test readers may share one script.
// Lifetime: the script must outlive every Database that uses it.
// Answering is restricted to backends via core::PassKey<detail::BackendAccess>.
class DatabaseScript {
public:
    DatabaseScript() = default;
    DatabaseScript(const DatabaseScript&) = delete;
    DatabaseScript& operator=(const DatabaseScript&) = delete;
    DatabaseScript(DatabaseScript&&) = delete;
    DatabaseScript& operator=(DatabaseScript&&) = delete;
    ~DatabaseScript() = default;

    void expectQuery(std::string sql, std::initializer_list<Param> params, QueryResult result);
    void expectExecute(std::string sql, std::initializer_list<Param> params, std::uint64_t affected);
    void expectFailure(StatementKind kind, std::string sql, std::initializer_list<Param> params);

    [[nodiscard]] std::vector<ReceivedStatement> received() const;
    void clear();

    [[nodiscard]] Expected<QueryResult> answerQuery(
        core::PassKey<detail::BackendAccess> key, std::string_view sql, std::span<const Param> params);
    [[nodiscard]] Expected<std::uint64_t> answerExecute(
        core::PassKey<detail::BackendAccess> key, std::string_view sql, std::span<const Param> params);

private:
    struct Expectation {
        StatementKind kind = StatementKind::Query;
        std::string sql;
        std::vector<std::optional<std::string>> params;
        std::variant<std::monostate, QueryResult, std::uint64_t> outcome;
    };

    [[nodiscard]] const Expectation* recordAndFindLocked(
        StatementKind kind, std::string_view sql, std::span<const Param> params);

    mutable std::mutex mutex_;
    std::vector<Expectation> expectations_;
    std::vector<ReceivedStatement> received_;
};

} // namespace atugcc::backend
