---
id: 030-02
title: PostgreSQL backend (libpqxx) behind Database — Windows link, connection outside the code
depends_on: [030-01, 030-03]
unblocks: []
approved: 2026-12-04
---

# Spec 030-02: PostgreSQL backend (libpqxx) behind `Database`

## 0. Assumptions (please review)

| # | Decision | Rejected alternative | Why |
|---|---|---|---|
| 1 | **`DatabaseBackend::Postgres` is a `detail::DatabaseConnection` over `pqxx::connection`** in `src/backend/backends/postgres_database.cpp`; the only file that includes `<pqxx/pqxx>` (impl.md §5a rule 4) | pqxx used in the facade or the sample | §5b: third-party headers only in the backend file |
| 2 | **Each statement runs in a `pqxx::nontransaction`** (autocommit), parameters through `pqxx::params` (NULL from `nullopt`), results as text, `execute` returns `affected_rows()` | `pqxx::work` per statement + commit | 030-01 Assumption 6: each statement commits on its own; nontransaction is exactly that, with no extra `BEGIN`/`COMMIT` round trips |
| 3 | **Errors**: `pqxx::broken_connection` (at create or in a call) → `ConnectFailed`; `pqxx::sql_error` and other `pqxx::failure` → `QueryFailed`. The server's message goes to the config's logger at `Warn` (SQL text yes, parameters and connection string no). No exception leaves the backend | let exceptions through | the facade promises `Expected` (030-01 Assumption 9) |
| 4 | **Build switch: `ATUGCC_BACKEND_DATABASE_BACKENDS` gets the value `postgres`** (e.g. `scripted;postgres`); it is declared in the root `CMakeLists.txt` above `project()` and selects the vcpkg feature `pqxx`. **`ATUGCC_ENABLE_PQXX` is removed**, and so is the `#ifdef ATUGCC_ENABLE_PQXX` in `main.cpp` | keep both options | two switches for one thing; 030-03 Assumption 13 left this to 030-02. The demo needs no `#ifdef`: it asks `availableBackends()` at run time |
| 5 | **KI-065 (Windows LNK2005): libpqxx and libpq link statically on Windows** through an overlay triplet `cmake/triplets/x64-windows.cmake` (the standard `x64-windows` settings, plus `VCPKG_LIBRARY_LINKAGE static` for `libpqxx` and `libpq` only), used only when `postgres` is selected (`VCPKG_OVERLAY_TRIPLETS` set before `project()`) | (a) keep the DLL and wrap pqxx in our own DLL; (b) `/FORCE:MULTIPLE`; (c) patch libpqxx | (a) the DLL would link `atugcc_core` too and hit the same clash inside; (b) hides real duplicates; (c) a patch to keep up with every libpqxx release. Static removes the DLL boundary that exports `std::string_view`; other ports (OpenSSL, Boost) stay as they are |
| 6 | **KI-064: the connection comes from the environment variable `ATUGCC_DB_CONNECTION`** (libpq conninfo or URI). The `postgres` demo reads it; unset → the demo prints how to set it and exits 1. `sample/sql_postgre.hpp` is deleted; the demo lives in `main.cpp` like the others and uses `Database` | a git-ignored config file | an env var needs no file format or path rule, works in VS Code `launch.json` (`environment`) and in a shell; libpq also reads `PGPASSWORD`/`~/.pgpass`, so the password need not be in the variable |
| 7 | **Tests against a real server are opt-in: `ATUGCC_TEST_PG_CONNECTION`.** The `Postgres` instance of `DatabaseConformance` and a Postgres thread test run when it is set and `GTEST_SKIP()` with the reason when not. CI does not set it | start a server in CI | 030-01 §5a rule 17 (a real backend that cannot start skips); a CI service container is a separate decision (§6) |
| 8 | **The test database**: the tests create and drop their own table (`atugcc_test_<pid>`), so any database the user names works; the WSL `atug` database is the documented example | a fixed schema prepared by hand | tests stay independent of what the user keeps in the database |
| 9 | **Postgres thread test under TSan** (030-01 testrecord AC-6 limit): with `ATUGCC_TEST_PG_CONNECTION` set, `linux-x64-tsan` runs 8 threads × 50 queries on one `Database` over the stateful connection, so a missing facade lock would show | no TSan run | closes the limit 030-01 recorded |
| 10 | **`CMakeUserPresets.example.json`**: the `-pqxx` presets become `windows-x64-debug-postgres` and `linux-x64-debug-postgres` with `ATUGCC_BACKEND_DATABASE_BACKENDS=scripted;postgres` | keep the old names | the option they set is gone (Assumption 4) |

## 1. Objective
Put PostgreSQL behind the `Database` facade of 030-01, so code that talks to PostgreSQL uses `atugcc::backend` and never `pqxx`. Fix the two follow-ups 030-03 left: the Windows link failure with the libpqxx DLL (KI-065) and the connection string with a password in the sample (KI-064). Run the conformance and thread tests of 030-01 against a real server.

## 2. Requirement Details

### 2.1 Public API Surface
No new public name. `Database::availableBackends()` contains `Postgres` when it is built; `create({.backend = Postgres, .connection = "..."})` connects. An empty `connection` is allowed (libpq then uses its environment: `PGHOST`, `PGDATABASE`, …).

### 2.2 Internal Implementation
- `src/backend/backends/postgres_database.cpp`: `PostgresConnection : detail::DatabaseConnection` holding `pqxx::connection`; `detail::makePostgresConnection(std::string_view conninfo, core::Logger*) -> Expected<std::unique_ptr<DatabaseConnection>>` (connect errors → `ConnectFailed`, logged without the conninfo).
- `src/backend/database_connection.hpp`: the factory declaration, under the compile definition `ATUGCC_BACKEND_POSTGRES` (set by CMake for `atugcc_backend` only, PRIVATE; one `#if` in the facade's `switch` and in `availableBackends()`, nowhere else; `// MACRO:` reason).
- `src/backend/CMakeLists.txt`: `postgres` in the list → the backend source, `find_package(libpqxx CONFIG)` / pkg-config fallback (moved from the root block of 030-03), `target_link_libraries(atugcc_backend PRIVATE libpqxx::pqxx)`.
- Root `CMakeLists.txt`: the list variable above `project()`, the feature and the overlay triplet (Assumptions 4, 5); the 030-03 PQXX block and option removed.
- `main.cpp`: the `postgres` demo uses `Database` and `ATUGCC_DB_CONNECTION`; listed always, says "not built" when `Postgres` is not in `availableBackends()`.

### 2.3 Platform Specifics
Windows: static libpqxx and libpq (Assumption 5); libpq's static link needs Windows system libraries (`ws2_32`, `secur32`, …), which vcpkg's `libpq` CMake config adds. Linux: system `libpqxx-dev` (shared) or vcpkg.

## 3. C++ Standard Evolution
N/A (a backend behind an existing API).

## 4. Edge Cases
- [ ] Thread safety: the facade mutex (030-01); `pqxx::connection` is used by one thread at a time; TSan test (Assumption 9).
- [ ] Lifetime: the connection closes in the backend's destructor; `QueryResult` is copied out of `pqxx::result`, no view into it survives.
- [ ] Platform: static link on Windows (Assumption 5), shared on Linux.
- [ ] Secrets: the conninfo is never logged, nor are parameters; libpq's own error text can contain host and user names (not passwords) — logged as is.
- [ ] A lost connection: the call returns `ConnectFailed`; no automatic reconnect (§6).
- [ ] UB: none new; all `pqxx` exceptions are caught by type at the backend boundary (no empty catch).

## 5. Acceptance Criteria
| ID | Criterion | Verified by |
|---|---|---|
| AC-1 | Windows `windows-x64-debug-postgres` configures, builds and links `atugcc_sample` (KI-065) | `build.py --preset windows-x64-debug-postgres --fresh` |
| AC-2 | Linux `linux-x64-debug-postgres` builds | `build.py --preset linux-x64-debug-postgres --fresh` |
| AC-3 | With `ATUGCC_TEST_PG_CONNECTION` set: `DatabaseConformance/Postgres` passes on Windows and Linux; without it, it skips with the reason | ctest output both ways |
| AC-4 | Postgres thread test clean under `linux-x64-tsan` (Assumption 9) | TSan preset with the variable set |
| AC-5 | `atugcc_sample postgres` with `ATUGCC_DB_CONNECTION` prints the rows of `userinfo` on Windows and Linux; without it, prints how to set it and exits 1 | run output |
| AC-6 | No `pqxx` outside `src/backend/backends/postgres_database.cpp` and CMake; `sample/sql_postgre.hpp` gone; no `ATUGCC_ENABLE_PQXX` left; no connection string in code (KI-064) | `git grep` counts |
| AC-7 | Default presets (no postgres) unchanged: full suite on Windows and Linux, no libpq installed | `build.py --test`; vcpkg install list |
| AC-8 | Docs gate; KI-064, KI-065 CLOSED | `lint_docs.py` |

## 6. Out of Scope
- PostgreSQL in CI (service container) — new KI if wanted.
- Reconnect, pool, transactions — KI-066.
- Binary result format, `COPY`, notifications.

## 7. Dependencies & Backends
libpqxx (BSD-3), libpq (PostgreSQL licence), OpenSSL (Apache-2.0) through the vcpkg feature `pqxx` or system packages, behind `detail::DatabaseConnection`.

## 8. Documentation Updates
| Document | Section | Change |
|---|---|---|
| [README.md](/README.md) | Environment-Specific Configuration item 4 | the `-postgres` presets, `ATUGCC_DB_CONNECTION`, `ATUGCC_TEST_PG_CONNECTION`; Windows link note removed |
| [docs/guides/linux_build_setup.md](/docs/guides/linux_build_setup.md) | §4 | option name, test variable |
| [.agent/rules/impl.md](/.agent/rules/impl.md) | §5b | real backends skip without their server variable |
| `CMakeUserPresets.example.json` | presets | Assumption 10 |
| [docs/known_issues.md](/docs/known_issues.md) | KI-064, KI-065 | CLOSED |

## 9. Technical Constraints
- Compiler: MSVC (VS 2026) / Clang 20 with libstdc++ 14 (Linux)
- CMake: 4.0+ (C++20 modules always on)
- C++ Standard: C++23 (C++20 minimum)

## 10. Context & References
- [030-01](/docs/specs/030_01_backend_database.md), [030-03](/docs/specs/030_03_pqxx_vcpkg.md), KI-064, KI-065
- [src/backend/database_connection.hpp](/src/backend/database_connection.hpp), [src/backend/database.cpp](/src/backend/database.cpp), [tests/backend/database_conformance.cpp](/tests/backend/database_conformance.cpp)

## 11. Implementation Plan
- [ ] CMake: list variable above `project()`, overlay triplet, backend target wiring, remove `ATUGCC_ENABLE_PQXX`
- [ ] `postgres_database.cpp`, factory, facade `switch` and `availableBackends()`
- [ ] Tests: conformance Postgres branch, Postgres thread test
- [ ] `main.cpp` demo; delete `sample/sql_postgre.hpp`
- [ ] Docs (§8)

## 12. Verification Plan
- [ ] AC-1, AC-2 (`--fresh`); AC-3, AC-4, AC-5 with the WSL server (`aadm`/`atug`)
- [ ] AC-6 `git grep`; AC-7 default presets; AC-8 `lint_docs.py`
- [ ] Every AC row has its evidence in `testrecord.md`

## History / Amendments
- 2026-12-04: drafted (user: 030-01 then 030-02).
- 2026-12-04: approved by the user.
- 2026-12-04 (plan): the tests use a session table (`CREATE TEMP TABLE atugcc_conformance`) instead of `atugcc_test_<pid>` (Assumption 8): the server drops it with the connection, so even a crashed test leaves nothing behind.
- 2026-12-04 (implementation, user decision): the overlay triplet makes vcpkg build every port from source, and `vcpkg-boost` failed on Windows (`file(RENAME "<dir>/" ...)` with a trailing slash fails under CMake 4.3 and later; reproduced with 4.3.1, 4.4.0, 4.4.3). Upstream fixed it in vcpkg `0455f51aaf` (#55332, 2026-11-30). The user chose to raise the baseline in `vcpkg-configuration.json` to that commit: boost 1.91 → 1.92, OpenSSL 3.6.3 → 3.6.5, libpqxx and libpq unchanged. AC-7 covers the default presets with the new baseline.
- 2026-12-04 (review): for `pqxx::sql_error` only the SQLSTATE and the SQL text are logged, not the server's message, which can quote a parameter value (Assumption 3, §4).
- 2026-12-04 (implementation): the tests read `ATUGCC_TEST_PG_CONNECTION` through `tests/backend/pg_test_connection.hpp` and the demo through a local helper in `main.cpp` (no header of another layer). Presets: also `linux-x64-tsan-postgres` (AC-4).
