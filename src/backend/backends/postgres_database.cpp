#include "database_connection.hpp"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <pqxx/pqxx>

#include "atugcc/core/logger.hpp"
#include "atugcc/core/ring_buffer.hpp"

namespace atugcc::backend::detail {

namespace {

[[nodiscard]] pqxx::params buildParams(std::span<const Param> params) {
    pqxx::params pqxxParams;
    pqxxParams.reserve(params.size());
    for (const auto& param : params) {
        if (param.text().has_value()) {
            pqxxParams.append(*param.text());
        } else {
            pqxxParams.append();
        }
    }
    return pqxxParams;
}

template <typename Fn>
[[nodiscard]] auto runStatement(core::Logger* logger,
                                std::string_view kind,
                                std::string_view sql,
                                Fn&& fn) -> Expected<std::invoke_result_t<Fn>> {
    try {
        return std::forward<Fn>(fn)();
    } catch (const pqxx::broken_connection& e) {
        if (logger != nullptr) {
            logger->log(core::Level::Warn,
                        "Postgres {} connection error for [{}]: {}",
                        kind,
                        sql,
                        e.what());
        }
        return std::unexpected(BackendError::ConnectFailed);
    } catch (const pqxx::sql_error& e) {
        // The server's message is not logged: it can quote a parameter value
        // (e.g. invalid input syntax for type integer: "..."); SQLSTATE and SQL text only (spec §4).
        if (logger != nullptr) {
            logger->log(core::Level::Warn,
                        "Postgres {} SQL error [{}] for [{}]",
                        kind,
                        e.sqlstate(),
                        sql);
        }
        return std::unexpected(BackendError::QueryFailed);
    } catch (const pqxx::failure& e) {
        if (logger != nullptr) {
            logger->log(core::Level::Warn,
                        "Postgres {} error for [{}]: {}",
                        kind,
                        sql,
                        e.what());
        }
        return std::unexpected(BackendError::QueryFailed);
    } catch (const std::exception& e) {
        if (logger != nullptr) {
            logger->log(core::Level::Warn,
                        "Postgres {} error for [{}]: {}",
                        kind,
                        sql,
                        e.what());
        }
        return std::unexpected(BackendError::QueryFailed);
    }
}

// Owning PostgreSQL connection; Database serialises calls under its mutex, so no internal locking is needed.
class PostgresConnection final : public DatabaseConnection {
public:
    explicit PostgresConnection(pqxx::connection conn, core::Logger* logger)
        : conn_(std::move(conn)), logger_(logger) {}

    [[nodiscard]] Expected<QueryResult> query(std::string_view sql, std::span<const Param> params) override {
        return runStatement(logger_, "query", sql, [&]() -> QueryResult {
            pqxx::nontransaction tx(conn_);
            const pqxx::result res = tx.exec(sql, buildParams(params));

            QueryResult out;
            const auto colCount = res.columns();
            out.columns.reserve(static_cast<std::size_t>(colCount));
            for (pqxx::row_size_type col = 0; col < colCount; ++col) {
                out.columns.emplace_back(res.column_name(col));
            }

            out.rows.reserve(static_cast<std::size_t>(res.size()));
            for (const auto& pqxxRow : res) {
                std::vector<std::optional<std::string>> cells;
                cells.reserve(static_cast<std::size_t>(colCount));
                for (pqxx::row_size_type col = 0; col < colCount; ++col) {
                    const auto field = pqxxRow[col];
                    if (field.is_null()) {
                        cells.emplace_back(std::nullopt);
                    } else {
                        cells.emplace_back(std::string(field.view()));
                    }
                }
                out.rows.emplace_back(std::move(cells));
            }
            return out;
        });
    }

    [[nodiscard]] Expected<std::uint64_t> execute(std::string_view sql, std::span<const Param> params) override {
        return runStatement(logger_, "execute", sql, [&]() -> std::uint64_t {
            pqxx::nontransaction tx(conn_);
            const pqxx::result res = tx.exec(sql, buildParams(params));
            return static_cast<std::uint64_t>(res.affected_rows());
        });
    }

private:
    pqxx::connection conn_;
    core::Logger* logger_ = nullptr;
};

} // namespace

Expected<std::unique_ptr<DatabaseConnection>> makePostgresConnection(std::string_view conninfo,
                                                                     core::Logger* logger) {
    try {
        pqxx::connection conn{std::string(conninfo)};
        // Row and Param text is UTF-8, whatever encoding the database uses.
        conn.set_client_encoding("UTF8");
        return std::make_unique<PostgresConnection>(std::move(conn), logger);
    } catch (const pqxx::broken_connection& e) {
        if (logger != nullptr) {
            logger->log(core::Level::Warn, "connect failed: {}", e.what());
        }
        return std::unexpected(BackendError::ConnectFailed);
    } catch (const pqxx::failure& e) {
        if (logger != nullptr) {
            logger->log(core::Level::Warn, "connect failed: {}", e.what());
        }
        return std::unexpected(BackendError::ConnectFailed);
    } catch (const std::exception& e) {
        if (logger != nullptr) {
            logger->log(core::Level::Warn, "connect failed: {}", e.what());
        }
        return std::unexpected(BackendError::ConnectFailed);
    }
}

} // namespace atugcc::backend::detail
