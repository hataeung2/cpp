#include "atugcc/backend/database_script.hpp"

#include <cstddef>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace atugcc::backend {

namespace {

[[nodiscard]] std::string_view kindToString(StatementKind kind) noexcept {
    switch (kind) {
        case StatementKind::Query:
            return "query";
        case StatementKind::Execute:
            return "execute";
    }
    return "unknown";
}

void appendEscaped(std::string& out, std::string_view text) {
    out.push_back('"');
    for (const char ch : text) {
        if (ch == '\\' || ch == '"') {
            out.push_back('\\');
        }
        out.push_back(ch);
    }
    out.push_back('"');
}

[[nodiscard]] std::vector<std::optional<std::string>> collectParamTexts(std::span<const Param> params) {
    std::vector<std::optional<std::string>> result;
    result.reserve(params.size());
    for (const Param& param : params) {
        result.push_back(param.text());
    }
    return result;
}

} // namespace

std::string toString(const ReceivedStatement& statement) {
    std::string out;
    out.append(kindToString(statement.kind));
    out.push_back('(');
    appendEscaped(out, statement.sql);
    out.append(", [");
    for (std::size_t i = 0; i < statement.params.size(); ++i) {
        if (i > 0) {
            out.append(", ");
        }
        if (statement.params[i].has_value()) {
            appendEscaped(out, *statement.params[i]);
        } else {
            out.append("NULL");
        }
    }
    out.append("])");
    if (!statement.matched) {
        out.append(" -> unmatched");
    }
    return out;
}

void DatabaseScript::expectQuery(std::string sql, std::initializer_list<Param> params, QueryResult result) {
    auto param_texts = collectParamTexts(std::span<const Param>{params.begin(), params.end()});
    std::scoped_lock lock(mutex_);
    expectations_.push_back(Expectation{
        .kind = StatementKind::Query,
        .sql = std::move(sql),
        .params = std::move(param_texts),
        .outcome = std::move(result),
    });
}

void DatabaseScript::expectExecute(std::string sql, std::initializer_list<Param> params, std::uint64_t affected) {
    auto param_texts = collectParamTexts(std::span<const Param>{params.begin(), params.end()});
    std::scoped_lock lock(mutex_);
    expectations_.push_back(Expectation{
        .kind = StatementKind::Execute,
        .sql = std::move(sql),
        .params = std::move(param_texts),
        .outcome = affected,
    });
}

void DatabaseScript::expectFailure(StatementKind kind, std::string sql, std::initializer_list<Param> params) {
    auto param_texts = collectParamTexts(std::span<const Param>{params.begin(), params.end()});
    std::scoped_lock lock(mutex_);
    expectations_.push_back(Expectation{
        .kind = kind,
        .sql = std::move(sql),
        .params = std::move(param_texts),
        .outcome = std::monostate{},
    });
}

std::vector<ReceivedStatement> DatabaseScript::received() const {
    std::scoped_lock lock(mutex_);
    return received_;
}

void DatabaseScript::clear() {
    std::scoped_lock lock(mutex_);
    expectations_.clear();
    received_.clear();
}

const DatabaseScript::Expectation* DatabaseScript::recordAndFindLocked(
    StatementKind kind, std::string_view sql, std::span<const Param> params) {
    auto param_texts = collectParamTexts(params);
    const Expectation* matched_expectation = nullptr;
    for (const Expectation& expectation : expectations_) {
        if (expectation.kind == kind && expectation.sql == sql && expectation.params == param_texts) {
            matched_expectation = &expectation;
            break;
        }
    }
    received_.push_back(ReceivedStatement{
        .kind = kind,
        .sql = std::string(sql),
        .params = std::move(param_texts),
        .matched = matched_expectation != nullptr,
    });
    return matched_expectation;
}

Expected<QueryResult> DatabaseScript::answerQuery(
    core::PassKey<detail::BackendAccess>, std::string_view sql, std::span<const Param> params) {
    std::scoped_lock lock(mutex_);
    const Expectation* match = recordAndFindLocked(StatementKind::Query, sql, params);
    if (match == nullptr) {
        return std::unexpected(BackendError::QueryFailed);
    }
    if (const auto* result = std::get_if<QueryResult>(&match->outcome)) {
        return *result;
    }
    return std::unexpected(BackendError::QueryFailed);
}

Expected<std::uint64_t> DatabaseScript::answerExecute(
    core::PassKey<detail::BackendAccess>, std::string_view sql, std::span<const Param> params) {
    std::scoped_lock lock(mutex_);
    const Expectation* match = recordAndFindLocked(StatementKind::Execute, sql, params);
    if (match == nullptr) {
        return std::unexpected(BackendError::QueryFailed);
    }
    if (const auto* affected = std::get_if<std::uint64_t>(&match->outcome)) {
        return *affected;
    }
    return std::unexpected(BackendError::QueryFailed);
}

} // namespace atugcc::backend
