#include "atugcc/backend/database.hpp"

#include <memory>
#include <mutex>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "atugcc/backend/database_script.hpp"
#include "atugcc/core/logger.hpp"
#include "atugcc/core/ring_buffer.hpp"
#include "database_connection.hpp"

namespace atugcc::backend {

namespace {

[[nodiscard]] std::string_view backendName(DatabaseBackend backend) noexcept {
    switch (backend) {
        case DatabaseBackend::Scripted:
            return "Scripted";
        case DatabaseBackend::Postgres:
            return "Postgres";
    }
    return "unknown";
}

void logCreateFailure(core::Logger* logger,
                      DatabaseBackend backend,
                      BackendError error) {
    if (logger != nullptr) {
        logger->log(core::Level::Warn,
                    "Database::create({}) failed: {}",
                    backendName(backend),
                    toString(error));
    }
}

void logStatementFailure(core::Logger* logger,
                         std::string_view kind,
                         BackendError error,
                         std::string_view sql) {
    if (logger != nullptr) {
        logger->log(core::Level::Warn,
                    "Database::{} failed ({}): {}",
                    kind,
                    toString(error),
                    sql);
    }
}

} // namespace

struct Database::Impl {
    std::mutex mutex;
    std::unique_ptr<detail::DatabaseConnection> connection;
    core::Logger* logger = nullptr;
};

Database::Database(std::unique_ptr<Impl> impl) noexcept
    : impl_(std::move(impl)) {}

Database::Database(Database&&) noexcept = default;

Database& Database::operator=(Database&&) noexcept = default;

Database::~Database() = default;

Expected<Database> Database::create(const DatabaseConfig& config) {
    std::unique_ptr<detail::DatabaseConnection> connection;
    switch (config.backend) {
        case DatabaseBackend::Scripted:
            if (config.script == nullptr) {
                logCreateFailure(config.logger, config.backend, BackendError::InvalidConfig);
                return std::unexpected(BackendError::InvalidConfig);
            }
            connection = detail::makeScriptedConnection(*config.script);
            break;
        case DatabaseBackend::Postgres: {
// MACRO: ATUGCC_BACKEND_POSTGRES is set by src/backend/CMakeLists.txt only when the postgres
// backend is built (spec 030-02 D4); this switch and availableBackends() are its only users here.
#if defined(ATUGCC_BACKEND_POSTGRES)
            auto made = detail::makePostgresConnection(config.connection, config.logger);
            if (!made) {
                logCreateFailure(config.logger, config.backend, made.error());
                return std::unexpected(made.error());
            }
            connection = std::move(*made);
            break;
#else
            logCreateFailure(config.logger, config.backend, BackendError::BackendNotBuilt);
            return std::unexpected(BackendError::BackendNotBuilt);
#endif
        }
        default:
            logCreateFailure(config.logger, config.backend, BackendError::InvalidConfig);
            return std::unexpected(BackendError::InvalidConfig);
    }

    auto impl = std::make_unique<Impl>();
    impl->connection = std::move(connection);
    impl->logger = config.logger;
    return Database(std::move(impl));
}

std::vector<DatabaseBackend> Database::availableBackends() {
#if defined(ATUGCC_BACKEND_POSTGRES)
    return {DatabaseBackend::Scripted, DatabaseBackend::Postgres};
#else
    return {DatabaseBackend::Scripted};
#endif
}

Expected<QueryResult> Database::query(std::string_view sql, std::initializer_list<Param> params) {
    if (impl_ == nullptr) {
        return std::unexpected(BackendError::ConnectFailed);
    }
    std::scoped_lock lock(impl_->mutex);
    auto result = impl_->connection->query(sql, std::span<const Param>(params.begin(), params.size()));
    if (!result) {
        logStatementFailure(impl_->logger, "query", result.error(), sql);
    }
    return result;
}

Expected<std::uint64_t> Database::execute(std::string_view sql, std::initializer_list<Param> params) {
    if (impl_ == nullptr) {
        return std::unexpected(BackendError::ConnectFailed);
    }
    std::scoped_lock lock(impl_->mutex);
    auto result = impl_->connection->execute(sql, std::span<const Param>(params.begin(), params.size()));
    if (!result) {
        logStatementFailure(impl_->logger, "execute", result.error(), sql);
    }
    return result;
}

} // namespace atugcc::backend
