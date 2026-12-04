// Compile-fail check (spec 030-01 plan D6): code outside the backend cannot answer from a
// DatabaseScript. answerQuery takes core::PassKey<detail::BackendAccess>, and only BackendAccess
// (src/backend/, not installed) can make that key, so user code cannot forge a received statement.
// The FORBIDDEN line is the only one that may fail; without it this file builds and links
// (atugcc_backend).
#include "atugcc/backend/database_script.hpp"

int main() {
    atugcc::backend::DatabaseScript script;
    script.expectQuery("SELECT 1", {}, {});
    const auto answer = script.answerQuery({}, "SELECT 1", {}); // FORBIDDEN: main is not detail::BackendAccess
    return static_cast<int>(script.received().size() + (answer ? 0U : 1U));
}
