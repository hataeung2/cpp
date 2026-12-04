// Public engine and backend headers include only standard and atugcc headers (spec 060-01 AC-3, plan D4; spec 030-01 AC-7).
#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

// C++23 standard library headers (C++ names, no C `.h` forms). A name not listed here is not a
// standard header, so an extensionless third-party header such as <QWidget> is refused.
constexpr std::string_view kStandardHeaders[] = {
    "algorithm", "any", "array", "atomic", "barrier", "bit", "bitset", "cassert", "cctype",
    "cerrno", "cfenv", "cfloat", "charconv", "chrono", "cinttypes", "climits", "clocale", "cmath",
    "codecvt", "compare", "complex", "concepts", "condition_variable", "coroutine", "csetjmp",
    "csignal", "cstdarg", "cstddef", "cstdint", "cstdio", "cstdlib", "cstring", "ctime", "cuchar",
    "cwchar", "cwctype", "deque", "exception", "execution", "expected", "filesystem", "flat_map",
    "flat_set", "format", "forward_list", "fstream", "functional", "future", "generator",
    "initializer_list", "iomanip", "ios", "iosfwd", "iostream", "istream", "iterator", "latch",
    "limits", "list", "locale", "map", "mdspan", "memory", "memory_resource", "mutex", "new",
    "numbers", "numeric", "optional", "ostream", "print", "queue", "random", "ranges", "ratio",
    "regex", "scoped_allocator", "semaphore", "set", "shared_mutex", "source_location", "span",
    "spanstream", "sstream", "stack", "stacktrace", "stdexcept", "stdfloat", "stop_token",
    "streambuf", "string", "string_view", "syncstream", "system_error", "thread", "tuple",
    "type_traits", "typeindex", "typeinfo", "unordered_map", "unordered_set", "utility",
    "valarray", "variant", "vector", "version",
};

bool isStandardHeader(std::string_view name) {
    return std::ranges::find(kStandardHeaders, name) != std::ranges::end(kStandardHeaders);
}

bool isAtugccHeader(std::string_view name) {
    return name.starts_with("atugcc/") && name.find("..") == std::string_view::npos;
}

std::string_view trim(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

bool isAllowedInclude(std::string_view directive) {
    if (directive.size() >= 2 && directive.front() == '<' && directive.back() == '>') {
        const std::string_view name = directive.substr(1, directive.size() - 2);
        return isAtugccHeader(name) || isStandardHeader(name);
    }
    if (directive.size() >= 2 && directive.front() == '"' && directive.back() == '"') {
        return isAtugccHeader(directive.substr(1, directive.size() - 2));
    }
    return false;
}

// The include directives of a file, or nullopt when the file cannot be read (a failure, not a pass).
std::optional<std::vector<std::string>> includeDirectives(const std::filesystem::path& file) {
    std::vector<std::string> directives;
    std::ifstream stream(file);
    if (!stream.is_open()) {
        return std::nullopt;
    }

    std::string line;
    while (std::getline(stream, line)) {
        std::string_view view = line;
        const auto commentPos = view.find("//");
        if (commentPos != std::string_view::npos) {
            view = view.substr(0, commentPos);
        }

        view = trim(view);
        if (view.empty() || view.front() != '#') {
            continue;
        }

        view = trim(view.substr(1));
        constexpr std::string_view kIncludePrefix = "include";
        if (!view.starts_with(kIncludePrefix)) {
            continue;
        }

        view = view.substr(kIncludePrefix.size());
        if (!view.empty() && !std::isspace(static_cast<unsigned char>(view.front())) &&
            view.front() != '<' && view.front() != '"') {
            continue;
        }

        view = trim(view);
        if (!view.empty()) {
            directives.emplace_back(view);
        }
    }
    return directives;
}

TEST(EngineHeaders, ClassifierRejectsThirdPartyAndPlatformHeaders) {
    EXPECT_FALSE(isAllowedInclude("<GLFW/glfw3.h>"));
    EXPECT_FALSE(isAllowedInclude("<windows.h>"));
    EXPECT_FALSE(isAllowedInclude("\"vulkan/vulkan.h\""));
    EXPECT_FALSE(isAllowedInclude("<entt/entt.hpp>"));
    EXPECT_FALSE(isAllowedInclude("\"error.hpp\""));
    EXPECT_FALSE(isAllowedInclude("<QWidget>"));
    EXPECT_FALSE(isAllowedInclude("<atugcc/../GLFW/glfw3.h>"));
    EXPECT_FALSE(isAllowedInclude("<stdio.h>"));

    EXPECT_TRUE(isAllowedInclude("<expected>"));
    EXPECT_TRUE(isAllowedInclude("<string_view>"));
    EXPECT_TRUE(isAllowedInclude("<atugcc/core/error.hpp>"));
    EXPECT_TRUE(isAllowedInclude("\"atugcc/engine/error.hpp\""));
}

void verifyDirectoryIncludes(const std::filesystem::path& headerDir) {
    ASSERT_TRUE(std::filesystem::exists(headerDir));

    std::size_t count = 0;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(headerDir)) {
        // Every file, whatever its extension (.hpp, .h, .inl): a public header is any file here.
        if (entry.is_regular_file()) {
            ++count;
            const auto directives = includeDirectives(entry.path());
            if (!directives) {
                ADD_FAILURE() << "Cannot read " << entry.path().string();
                continue;
            }
            for (const auto& directive : *directives) {
                if (!isAllowedInclude(directive)) {
                    ADD_FAILURE() << "Disallowed include in " << entry.path().string() << ": " << directive;
                }
            }
        }
    }
    ASSERT_GE(count, 1u);
}

TEST(EngineHeaders, OnlyStdAndAtugccIncludes) {
    verifyDirectoryIncludes(std::filesystem::path(ATUGCC_SOURCE_DIR) / "include/atugcc/engine");
}

TEST(BackendHeaders, OnlyStdAndAtugccIncludes) {
    verifyDirectoryIncludes(std::filesystem::path(ATUGCC_SOURCE_DIR) / "include/atugcc/backend");
}

} // namespace
