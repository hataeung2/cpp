#pragma once

// Opt-in PostgreSQL server for the backend tests (spec 030-02 Assumption 7).

#include <cstdlib>
#include <memory>
#include <optional>
#include <string>

namespace atugcc::backend::test {

// libpq conninfo or URI from ATUGCC_TEST_PG_CONNECTION; std::nullopt when unset or empty.
[[nodiscard]] inline std::optional<std::string> testPgConnection() {
    constexpr const char* kName = "ATUGCC_TEST_PG_CONNECTION";
#ifdef _WIN32
    // MACRO: MSVC deprecates std::getenv (C4996, an error under /WX); _dupenv_s is its replacement.
    char* raw = nullptr;
    std::size_t length = 0;
    if (_dupenv_s(&raw, &length, kName) != 0 || raw == nullptr) {
        return std::nullopt;
    }
    const std::unique_ptr<char, decltype(&std::free)> buffer(raw, &std::free);
    std::string value(buffer.get());
#else
    const char* raw = std::getenv(kName);
    if (raw == nullptr) {
        return std::nullopt;
    }
    std::string value(raw);
#endif
    if (value.empty()) {
        return std::nullopt;
    }
    return value;
}

} // namespace atugcc::backend::test
