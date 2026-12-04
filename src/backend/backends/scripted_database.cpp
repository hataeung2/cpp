#include "database_connection.hpp"

#include <cstdint>
#include <memory>
#include <span>
#include <string_view>

#include "backend_access.hpp"
#include "atugcc/backend/database_script.hpp"

namespace atugcc::backend::detail {

namespace {

// Non-owning scripted connection; the DatabaseConfig contract guarantees script outlives Database.
// No locking or logging here: Database serialises calls and DatabaseScript locks itself.
class ScriptedConnection final : public DatabaseConnection {
public:
    explicit ScriptedConnection(DatabaseScript& script) noexcept : script_(script) {}

    [[nodiscard]] Expected<QueryResult> query(std::string_view sql, std::span<const Param> params) override {
        return BackendAccess::answerQuery(script_, sql, params);
    }

    [[nodiscard]] Expected<std::uint64_t> execute(std::string_view sql, std::span<const Param> params) override {
        return BackendAccess::answerExecute(script_, sql, params);
    }

private:
    DatabaseScript& script_;
};

} // namespace

std::unique_ptr<DatabaseConnection> makeScriptedConnection(DatabaseScript& script) {
    return std::make_unique<ScriptedConnection>(script);
}

} // namespace atugcc::backend::detail
