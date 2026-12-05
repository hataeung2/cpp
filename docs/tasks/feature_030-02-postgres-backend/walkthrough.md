# Walkthrough 030-02: PostgreSQL backend (libpqxx) behind Database

## Result
- `DatabaseBackend::Postgres` works through `atugcc::backend::Database`: `src/backend/backends/postgres_database.cpp` is the only file that includes libpqxx (nontransaction per statement, `pqxx::params`, text results, UTF-8 client encoding, exceptions mapped to `ConnectFailed` / `QueryFailed`, no parameter value or conninfo in the log).
- One build switch: `ATUGCC_BACKEND_DATABASE_BACKENDS=scripted;postgres`, declared before `project()`; `ATUGCC_ENABLE_PQXX` is gone. Presets `windows-x64-debug-postgres`, `linux-x64-debug-postgres`, `linux-x64-tsan-postgres` in `CMakeUserPresets.example.json`.
- KI-065 closed: on Windows the overlay triplet `cmake/triplets/x64-windows.cmake` links libpqxx and libpq statically; `atugcc_sample` links.
- KI-064 closed: `sample/sql_postgre.hpp` deleted; the `postgres` demo reads `ATUGCC_DB_CONNECTION`, the tests `ATUGCC_TEST_PG_CONNECTION` (unset → skip with the reason).
- vcpkg baseline raised to `0455f51aaf` (user decision): the `vcpkg-boost` helper of the old baseline cannot build under CMake 4.3+ on Windows, which every from-source build of boost hit (boost 1.92, OpenSSL 3.6.5 now).
- The 030-01 limit is closed: the Postgres thread test fails under TSan when the facade lock is removed.

Evidence: [testrecord.md](testrecord.md) (Windows and Linux 80/80 on default and postgres presets, Postgres tests run against the WSL server, TSan clean).

## Follow-ups
- None new. Out of scope and unchanged: PostgreSQL in CI (spec §6), KI-066 (transactions, pool).
- KI-020 (`PlaygroundServer` timing) failed again under parallel build load (testrecord R8).

## Units
No `lead (fallback)` units. agy flash wrote the backend (U1) and the Postgres test file (T1). Review fixes by the lead: SQL error log without the server message, UTF-8 client encoding, triplet line, `CMakePresets.json` option, env helper buffer, two 030-01 tests made build-independent. Run-time lessons: a restored file kept its old mtime and ninja reused a mutated object (testrecord R13); WSL stops when idle, so a Windows run against the WSL server needs WSL kept running (R9).
