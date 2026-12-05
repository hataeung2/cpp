# Test record 030-02: PostgreSQL backend (libpqxx) behind Database

- Spec: [030_02_postgres_backend.md](/docs/specs/030_02_postgres_backend.md), plan: [plan.md](plan.md)
- Branch: `feature/030-02-postgres-backend`
- Server: WSL PostgreSQL, database `atug`, user `aadm`; `ATUGCC_TEST_PG_CONNECTION=host=127.0.0.1 port=5432 dbname=atug user=aadm`, password through `PGPASSWORD` on the command line only.

## Runs
| Run | Command | Code | Result | Notes |
|---|---|---|---|---|
| R1 | `build.py --preset windows-x64-debug-postgres --fresh` | U1–U3 first versions | vcpkg failed: `boost-headers` `file RENAME failed ... The parameter is incorrect` (twice) | the overlay triplet changes every port's ABI, so all 36 ports build from source; reproduced outside vcpkg: `file(RENAME "<dir>/" "<dir>.tmp/")` fails with CMake 4.3.1, 4.4.0, 4.4.3, works without the trailing slash |
| R2 | `build.py --preset linux-x64-debug-postgres --fresh` | same | build error: `pattern/detail/event_stream.hpp` not self-contained | env helper of another layer dropped; own helpers (spec History) |
| R3 | same, after fixes | | build ok; `--gtest-filter '*DatabaseConformance*:PostgresDatabase.*'` with the server 15/15; demo prints `User ID: 1, User Name: test`, without the variable exit 1 | AC-2, AC-3/AC-5 (Linux, first evidence) |
| R4 | `linux-x64-tsan-postgres`, same filter | | 15/15, no TSan report | |
| R5 | R4 with the facade lock in `Database::query` removed (mutation) | mutated | `ConcurrentQueriesOnOneDatabase` FAILED, 13 `ThreadSanitizer: data race` | the test sees a missing lock (closes 030-01 AC-6 limit); source restored |
| R6 | `build.py --preset windows-x64-debug-postgres --fresh` with a local `vcpkg-boost` overlay port (slashes dropped, scratch, not committed) | | build ok, no LNK2005; `pq.lib`, `pqxx.lib` static, no `pq*.dll`; 15/15 with the server; demo ok | proves static linking fixes KI-065 |
| R7 | baseline raised to `0455f51aaf` (user decision); `windows-x64-debug-postgres --fresh --test`, `windows-x64-debug --fresh --test`, no overlay port | | boost 1.92 built from source on both (`Restored 0`); default 80/80; postgres 78/80: `CreatePostgresReturnsBackendNotBuilt`, `AvailableBackendsContainsOnlyScripted` | the two 030-01 tests assumed no Postgres; rewritten to hold in both builds (`PostgresIsListedExactlyWhenBuilt`, `AvailableBackendsListScriptedFirstAndEachOnce`) |
| R8 | Linux full suites during R7 | | `PlaygroundServer` failed on both presets (span pause 0.75 s / 0.83 s, a job over 5 s) | KI-020 timing flake under load (Windows build running); passes in R10 |
| R9 | final `windows-x64-debug-postgres --fresh --test --report` with the server | final | 79/80: every server test failed at `create` | WSL had stopped (idle) while Windows ran first; R11 |
| R10 | final Linux: `linux-x64-debug --fresh --test --report`; `linux-x64-debug-postgres --fresh --test --report` with the server; demo both ways | final | 80/80 (`out/test-reports/linux-x64-debug/20261204-171116/`); 80/80, 11 Postgres tests COMPLETED (`out/test-reports/linux-x64-debug-postgres/20261204-171841/`); demo row / exit 1 | AC-2, AC-3, AC-5, AC-7 (Linux) |
| R11 | `windows-x64-debug-postgres --test --report` with WSL kept running | final | 80/80, 11 Postgres tests COMPLETED (`out/test-reports/windows-x64-debug-postgres/20261204-172815/`); demo prints `User ID: 1, User Name: test`; without the variable exit 1 (R9) | AC-1, AC-3, AC-5 (Windows) |
| R12 | `windows-x64-debug --fresh --test --report` | final | 80/80 (`out/test-reports/windows-x64-debug/20261204-170638/`); Postgres tests SKIPPED with the reason, `PostgresIsListedExactlyWhenBuilt` passes | AC-7 (Windows) |
| R13 | `linux-x64-tsan-postgres --gtest-filter '*DatabaseConformance*:PostgresDatabase.*:Database.*' --report` | final | 23/23, no TSan report (`out/test-reports/linux-x64-tsan-postgres/20261204-173201/`) | AC-4. An earlier run showed races: its `database.cpp.o` was the R5 mutant (restoring the file kept its old mtime, so ninja did not rebuild); the file was touched and rebuilt |
| R14 | `git grep --untracked` for `pqxx`, `ATUGCC_ENABLE_PQXX`, `password=` outside docs | final | `pqxx` only in `postgres_database.cpp`, `CMakeLists.txt`, `src/backend/CMakeLists.txt`, the triplet, `vcpkg.json`; the other two: none | AC-6 |
| R15 | `archive_docs.py`, `lint_docs.py` | final | exit 0 | AC-8 |

## Acceptance criteria
| AC | Evidence | Result |
|---|---|---|
| AC-1 | R6, R7, R11: `atugcc_sample.exe` links, no LNK2005 | Pass |
| AC-2 | R3, R10 | Pass |
| AC-3 | R10, R11 (11 Postgres tests COMPLETED each); R12 skip with reason | Pass |
| AC-4 | R13; R5 shows the test fails without the lock | Pass |
| AC-5 | R10, R11, R9 (without the variable: guidance, exit 1) | Pass |
| AC-6 | R14; `sample/sql_postgre.hpp` deleted | Pass, see note |
| AC-7 | R10, R12 with the new baseline | Pass |
| AC-8 | R15; KI-064, KI-065 CLOSED | Pass |

**AC-6 note**: two `host=` strings remain in code, neither with a password: the example in the demo's help message (`main.cpp`) and the deliberately unreachable `host=127.0.0.1 port=1` in the tests. KI-064 was about credentials in code; accepted.

## Reviews
| Unit | Reviewer | Question | Findings | Resolution |
|---|---|---|---|---|
| U1, U2 | codex luna (high) | exceptions, secrets, lifetime, NULL params, CMake order, triplet, PRIVATE link | server message of `sql_error` can quote a parameter value; `Logger::log` may throw inside a catch (low); headers not readable (build dir being rebuilt) | `sql_error` logs SQLSTATE and SQL only (spec History); logger throw accepted: only on allocation failure, same as the 030-01 facade; the lead checked the unread items: `params::append()` appends NULL, catch order, triplet vs built-in (`VCPKG_PROVIDED_FORTRAN` added), static libpq links (R6) |
| U3, T1, D1 | cpp-reviewer | tests can fail, demo, env helpers, AC-6, docs | `ATUGCC_ENABLE_PQXX` in `CMakePresets.json` (medium); UTF-8 assumption; `host=` strings; `_dupenv_s` leak on throw; plan D6 stale; blank lines | all fixed (`set_client_encoding("UTF8")`, `unique_ptr` buffer), `host=` accepted (AC-6 note) |
