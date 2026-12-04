#pragma once

// Internal, not installed; backends and backend unit tests use it (spec 030-01).

#include <cstdint>
#include <span>
#include <string_view>

#include "atugcc/backend/database.hpp"
#include "atugcc/backend/database_script.hpp"
#include "atugcc/backend/error.hpp"

namespace atugcc::backend::detail {

struct BackendAccess {
    [[nodiscard]] static Expected<QueryResult> answerQuery(
        DatabaseScript& script, std::string_view sql, std::span<const Param> params) {
        return script.answerQuery({}, sql, params);
    }

    [[nodiscard]] static Expected<std::uint64_t> answerExecute(
        DatabaseScript& script, std::string_view sql, std::span<const Param> params) {
        return script.answerExecute({}, sql, params);
    }
};

} // namespace atugcc::backend::detail
