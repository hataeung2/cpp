#pragma once

// Pure abstract backend interface for Database (impl.md §5a rule 3, plan D7).
// Internal, not installed.

#include <cstdint>
#include <memory>
#include <span>
#include <string_view>

#include "atugcc/backend/database.hpp"
#include "atugcc/backend/error.hpp"

namespace atugcc::backend::detail {

// Pure abstract connection interface implemented by each database backend.
// One statement per call; the Database facade serialises calls under its mutex, so implementations need not be
// thread-safe. Failures are reported as BackendError values; detailed diagnostics go to the facade's logger.
class DatabaseConnection {
public:
    virtual ~DatabaseConnection() = default;

    DatabaseConnection(const DatabaseConnection&) = delete;
    DatabaseConnection& operator=(const DatabaseConnection&) = delete;
    DatabaseConnection(DatabaseConnection&&) = delete;
    DatabaseConnection& operator=(DatabaseConnection&&) = delete;

    [[nodiscard]] virtual Expected<QueryResult> query(std::string_view sql, std::span<const Param> params) = 0;
    [[nodiscard]] virtual Expected<std::uint64_t> execute(std::string_view sql, std::span<const Param> params) = 0;

protected:
    DatabaseConnection() = default;
};

[[nodiscard]] std::unique_ptr<DatabaseConnection> makeScriptedConnection(DatabaseScript& script);

} // namespace atugcc::backend::detail
