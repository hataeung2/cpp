# Plan 030-02: PostgreSQL backend (libpqxx) behind Database

Spec: [/docs/specs/030_02_postgres_backend.md](/docs/specs/030_02_postgres_backend.md) (approved 2026-12-04). Branch `feature/030-02-postgres-backend`.

## Design decisions
- **D1 Build list above `project()`**: `ATUGCC_BACKEND_DATABASE_BACKENDS` (cache, default `scripted`) moves from `src/backend/CMakeLists.txt` to the root, before the toolchain block. `postgres` in it → `VCPKG_MANIFEST_FEATURES += pqxx` and `VCPKG_OVERLAY_TRIPLETS += cmake/triplets`. `src/backend/CMakeLists.txt` keeps the validation (known: `scripted`, `postgres`).
- **D2 Overlay triplet** `cmake/triplets/x64-windows.cmake`: the standard `x64-windows` lines, plus `VCPKG_LIBRARY_LINKAGE static` when `PORT` is `libpqxx` or `libpq` (spec Assumption 5). It replaces the built-in `x64-windows` only when postgres is selected.
- **D3 Backend wiring**: the libpqxx lookup of 030-03 (CMake config, else pkg-config) moves into `src/backend/CMakeLists.txt`; `atugcc_backend` gets `backends/postgres_database.cpp`, `PRIVATE libpqxx::pqxx` and `PRIVATE ATUGCC_BACKEND_POSTGRES`. The root PQXX block, option and sample link lines go.
- **D4 Factory**: `detail::makePostgresConnection(std::string_view conninfo, core::Logger* logger) -> Expected<std::unique_ptr<DatabaseConnection>>`, declared in `database_connection.hpp` inside `#if defined(ATUGCC_BACKEND_POSTGRES)` (`// MACRO:` reason); the facade's `switch` and `availableBackends()` have the only other `#if`.
- **D5 Demo**: `main.cpp` `postgres` demo always listed; uses `Database`, reads `ATUGCC_DB_CONNECTION` (unset → how to set it, exit 1), prints `User ID: n, User Name: s`; `Postgres` not built → says so, exit 1. `sample/sql_postgre.hpp` deleted.
- **D6 Tests**: `DatabaseConformance` Postgres branch reads `ATUGCC_TEST_PG_CONNECTION` (unset → `GTEST_SKIP`), creates the session table `CREATE TEMP TABLE atugcc_conformance` for the execute case (spec History); `tests/backend/test_postgres_database.cpp`: create with a bad conninfo → `ConnectFailed` (always runs when built: `host=127.0.0.1 port=1` refuses), threads 8×50 on one Database (needs the variable).

## Units

| Unit | File | Change (what, where, AC) | Check | Risky | Author | Reviewer | Tokens (in / out) | Status |
|---|---|---|---|---|---|---|---|---|
| U1 | `src/backend/backends/postgres_database.cpp`, `src/backend/database_connection.hpp` | PostgresConnection, factory (spec Assumptions 1–3, D4) | build `-postgres` presets | yes (third-party exceptions, lifetime) | agy flash | codex luna: server message can quote a parameter → SQLSTATE and SQL only; logger may throw (low, accepted); review fixes lead (small); UTF8 client encoding (cpp-reviewer finding) | 71k / 9k | done |
| U2 | `CMakeLists.txt`, `src/backend/CMakeLists.txt`, `cmake/triplets/x64-windows.cmake`, `src/backend/database.cpp` (switch), `CMakeUserPresets.example.json`, `CMakePresets.json`, `vcpkg.json`, `vcpkg-configuration.json` | D1–D4, baseline raise (AC-1, AC-2, AC-7) | configure both; default presets unchanged | yes (several files together) | lead (small) | codex luna: none on CMake; triplet `VCPKG_PROVIDED_FORTRAN` added (lead check against the built-in triplet); cpp-reviewer: `ATUGCC_ENABLE_PQXX` left in `CMakePresets.json` → removed | — | done |
| U3 | `main.cpp`, delete `sample/sql_postgre.hpp` | D5 (AC-5, AC-6) | run demo with and without the variable | no | lead (small) | cpp-reviewer: `_dupenv_s` buffer to `unique_ptr`, blank lines; fixed | — | done |
| T1 | `tests/backend/database_conformance.cpp`, `tests/backend/test_postgres_database.cpp`, `tests/backend/pg_test_connection.hpp`, `tests/backend/test_database.cpp`, `tests/CMakeLists.txt` | D6 (AC-3, AC-4) | ctest with and without the variable | no | agy flash (`test_postgres_database.cpp`); lead (small) the rest | cpp-reviewer: none blocking; two 030-01 tests assumed no Postgres (found by the run) → rewritten to hold in both builds (lead) | 54k / 8k | done |
| D1 | README, linux guide, impl.md §5b, KIs, 030-03 spec link | spec §8 (AC-8) | `lint_docs.py` | no | lead | cpp-reviewer: plan D6 stale → fixed | — | done |
