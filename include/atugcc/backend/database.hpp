#pragma once

// Public facade and value types for the database backend layer (spec 030-01).

#include <array>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

#include "atugcc/backend/error.hpp"

namespace atugcc::core {
class Logger;
} // namespace atugcc::core

namespace atugcc::backend {

namespace detail {

template <typename T>
concept ParamIntegral = std::integral<T>
    && !std::same_as<T, bool>
    && !std::same_as<T, char>
    && !std::same_as<T, signed char>
    && !std::same_as<T, unsigned char>
    && !std::same_as<T, wchar_t>
    && !std::same_as<T, char8_t>
    && !std::same_as<T, char16_t>
    && !std::same_as<T, char32_t>;

template <typename T>
struct IsOptional : std::false_type {};

template <typename U>
struct IsOptional<std::optional<U>> : std::true_type {};

template <typename T>
concept SupportedRowScalar = std::same_as<T, std::remove_cv_t<T>>
    && (std::same_as<T, std::string>
        || std::same_as<T, bool>
        || std::floating_point<T>
        || (std::integral<T>
            && !std::same_as<T, wchar_t>
            && !std::same_as<T, char8_t>
            && !std::same_as<T, char16_t>
            && !std::same_as<T, char32_t>));

} // namespace detail

// Every value is always declared; a backend not compiled into this build makes Database::create() return BackendNotBuilt.
enum class DatabaseBackend {
    Scripted,
    Postgres,
};

// Positional parameter value ($1..$n) stored as text; std::nullopt represents SQL NULL.
class Param {
public:
    Param(std::string_view text) : text_(std::string(text)) {}

    Param(const std::string& text) : text_(text) {}

    Param(const char* text) {
        if (text != nullptr) {
            text_.emplace(text);
        }
    }

    Param(std::nullptr_t) noexcept : text_(std::nullopt) {}

    template <detail::ParamIntegral T>
    Param(T value) {
        std::array<char, 32> buf{};
        const auto [ptr, ec] = std::to_chars(buf.data(), buf.data() + buf.size(), value);
        if (ec == std::errc{}) {
            text_.emplace(buf.data(), ptr);
        }
    }

    template <std::floating_point T>
    Param(T value) {
        std::array<char, 64> buf{};
        const auto [ptr, ec] = std::to_chars(buf.data(), buf.data() + buf.size(), value);
        if (ec == std::errc{}) {
            text_.emplace(buf.data(), ptr);
        }
    }

    template <std::same_as<bool> T>
    Param(T value) : text_(value ? "true" : "false") {}

    [[nodiscard]] const std::optional<std::string>& text() const noexcept {
        return text_;
    }

private:
    std::optional<std::string> text_;
};

// Single result row storing each cell as text (std::nullopt represents SQL NULL).
class Row {
public:
    Row() = default;

    explicit Row(std::vector<std::optional<std::string>> cells) : cells_(std::move(cells)) {}

    [[nodiscard]] std::size_t size() const noexcept {
        return cells_.size();
    }

    template <typename T>
    [[nodiscard]] Expected<T> get(std::size_t column) const;

    friend bool operator==(const Row&, const Row&) = default;

private:
    std::vector<std::optional<std::string>> cells_;
};

template <typename T>
[[nodiscard]] Expected<T> Row::get(std::size_t column) const {
    if constexpr (detail::IsOptional<T>::value) {
        using ValueType = typename T::value_type;
        static_assert(detail::SupportedRowScalar<ValueType>,
                      "Row::get<std::optional<U>>: U must be std::string, bool, integral, or floating-point");
        if (column >= cells_.size()) {
            return std::unexpected(BackendError::NoSuchColumn);
        }
        if (!cells_[column].has_value()) {
            return T{std::nullopt};
        }
        Expected<ValueType> inner = get<ValueType>(column);
        if (!inner) {
            return std::unexpected(inner.error());
        }
        return T{std::move(*inner)};
    } else {
        static_assert(detail::SupportedRowScalar<T>,
                      "Row::get<T>: T must be std::string, bool, integral, floating-point, or std::optional of those");
        if (column >= cells_.size()) {
            return std::unexpected(BackendError::NoSuchColumn);
        }
        if (!cells_[column].has_value()) {
            return std::unexpected(BackendError::NullValue);
        }
        const std::string& text = *cells_[column];
        if constexpr (std::same_as<T, std::string>) {
            return text;
        } else if constexpr (std::same_as<T, bool>) {
            if (text == "t" || text == "true" || text == "1") {
                return true;
            }
            if (text == "f" || text == "false" || text == "0") {
                return false;
            }
            return std::unexpected(BackendError::TypeMismatch);
        } else {
            if (text.empty()) {
                return std::unexpected(BackendError::TypeMismatch);
            }
            T value{};
            const char* const begin = text.data();
            const char* const end = text.data() + text.size();
            const auto [ptr, ec] = std::from_chars(begin, end, value);
            if (ec != std::errc{} || ptr != end) {
                return std::unexpected(BackendError::TypeMismatch);
            }
            return value;
        }
    }
}

struct QueryResult {
    std::vector<std::string> columns{};
    std::vector<Row> rows{};

    // Returns the index of the first column with the given name, or std::nullopt if not found.
    [[nodiscard]] std::optional<std::size_t> column(std::string_view name) const {
        for (std::size_t i = 0; i < columns.size(); ++i) {
            if (columns[i] == name) {
                return i;
            }
        }
        return std::nullopt;
    }

    friend bool operator==(const QueryResult&, const QueryResult&) = default;
};

class DatabaseScript;

struct DatabaseConfig {
    DatabaseBackend backend = DatabaseBackend::Scripted;
    // Backend-specific connection string (Postgres: libpq conninfo); never logged.
    std::string connection{};
    // Required when backend is Scripted (else InvalidConfig); not owned, must outlive Database.
    DatabaseScript* script = nullptr;
    // Optional logger; not owned (nullptr disables logging), must outlive Database.
    core::Logger* logger = nullptr;
};

// Thread-safe database facade (one statement at a time across threads).
// Each statement commits on its own. Calling query() or execute() on a moved-from object returns ConnectFailed.
// CONTRACT: moving, assigning or destroying a Database while another thread calls it is a data race, as for any
// object; a lock outside the Impl would be needed to make that safe, and no caller moves a shared connection.
class Database {
public:
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&&) noexcept;
    Database& operator=(Database&&) noexcept;
    ~Database();

    [[nodiscard]] static Expected<Database> create(const DatabaseConfig& config);
    [[nodiscard]] static std::vector<DatabaseBackend> availableBackends();

    [[nodiscard]] Expected<QueryResult> query(std::string_view sql, std::initializer_list<Param> params = {});
    [[nodiscard]] Expected<std::uint64_t> execute(std::string_view sql, std::initializer_list<Param> params = {});

private:
    struct Impl;
    explicit Database(std::unique_ptr<Impl> impl) noexcept;

    std::unique_ptr<Impl> impl_;
};

} // namespace atugcc::backend
