# Test record 030-01: atugcc::backend 구조와 첫 시스템 Database

- Spec: [030_01_backend_database.md](/docs/specs/030_01_backend_database.md), plan: [plan.md](plan.md)
- Branch: `feature/030-01-backend-database`

## Runs
| Run | Command | Code | Result | Notes |
|---|---|---|---|---|
| R1 | `build.py --preset windows-x64-debug --target atugcc_backend` | U1–U6 | exit 0, 0 warnings | |
| R2 | `build.py --preset windows-x64-debug --label unit` | + T1–T5 first versions | scenario build error (raw string `R"(...)"` ended at `$2)"`), then `BackendModule` failed: test expected `matched == false` for a statement `expectFailure` answered | both test errors, not code: delimiter `R"sql(...)sql"`; assertion corrected to plan D5 (an answered failure is matched) |
| R3 | `build.py --preset linux-x64-debug --test` | same | build error: Clang 20 `-Wmissing-designated-field-initializers` for `DatabaseConfig::connection` | public aggregate members now default to `{}` (spec History) |
| R4 | `build.py --preset windows-x64-debug --label unit`, `--label scenario` | + review fixes | 10/10 (incl. `compile_fail.param_pointer`, `compile_fail.script_answer_outside`), 5/5 | |
| R5 | `build.py --preset linux-x64-debug --test --report` (before the review fixes) | | 79/80: `PlaygroundServer` span-flood pause 0.71 s (KI-020, unrelated) | |
| R6 | `build.py --preset linux-x64-debug --test --report` | final | exit 0, 80/80, 0 warnings | report `out/test-reports/linux-x64-debug/20261204-152511/` |
| R7 | `build.py --preset linux-x64-tsan --label unit --report` | final | 10/10, no TSan report | report `out/test-reports/linux-x64-tsan/20261204-153100/`; `AllTests` runs `Database.ConcurrentQueriesOnOneDatabase`, `Database.TwoDatabasesSharingOneScriptFromTwoThreads` |
| R8 | `build.py --preset linux-x64-tsan --label scenario --report` | final | 5/5 | report `out/test-reports/linux-x64-tsan/20261204-153345/` |
| R9 | `build.py --preset windows-x64-debug --test --report` | final | exit 0, 80/80, 0 warnings | report `out/test-reports/windows-x64-debug/20261204-153405/` |
| R10 | `git diff --stat main -- vcpkg.json` | final | empty: no new vcpkg package | AC-8 |
| R11 | `lint_docs.py` after `archive_docs.py` | final | exit 0 | |

## Acceptance criteria
| AC | Evidence | Result |
|---|---|---|
| AC-1 | `Database.CreateWithScriptedSucceeds`, `CreateScriptedWithoutScriptFailsInvalidConfig`, `CreatePostgresReturnsBackendNotBuilt`, `AvailableBackendsContainsOnlyScripted` (R4, R6, R9) | Pass |
| AC-2 | `DatabaseScript.*` unit tests; scenario `DatabaseScripted.ListUsersAndHandleFailures` (order and `toString` of all 4 statements) | Pass |
| AC-3 | `DatabaseRow.*` incl. `TypeMismatchForFloatingInt64AndOptional`, `NoSuchColumn`; `static_assert(!HasSubscript<Row>)` | Pass |
| AC-4 | `DatabaseParam.FormatsSupportedTypesAndNulls` (incl. `0.1` → `"0.1"`); `static_assert`s for character types and pointers; `compile_fail.param_pointer` | Pass |
| AC-5 | `DatabaseConformance/*` over `availableBackends()` (Scripted; Postgres branch skips with a reason until 030-02) | Pass |
| AC-6 | R7: TSan clean on the two thread tests | Pass, with the limit below |
| AC-7 | `BackendHeaders.OnlyStdAndAtugccIncludes`; `BackendModule.*` (`import atugcc.backend;` only, every exported name) | Pass |
| AC-8 | R6, R9, R10 | Pass |
| AC-9 | impl.md §5b; R11 | Pass |

**Known limit (AC-6)**: the facade's mutex in `Database::Impl` cannot be observed with the scripted backend alone: `ScriptedConnection` is stateless and `DatabaseScript` locks itself, so removing the facade lock would still pass under TSan. The lock was reviewed (codex luna, U5). 030-02 runs the thread and conformance tests against the stateful Postgres connection under `linux-x64-tsan` (todo 030-02 line).

## Reviews
| Unit | Reviewer | Question | Findings | Resolution |
|---|---|---|---|---|
| U2 | codex luna (high) | Param overloads, Row::get errors, warnings, spec §2.1 | none | |
| U3 | codex luna (high) | locking, matching, PassKey, `toString` format | none | |
| U4, U6 | cpp-reviewer | D7, D9, module export list, PRIVATE include leak | none | |
| U5 | codex luna (high) | concurrency, create errors, secrets in log, lifetime | move or destroy while another thread calls → race | `CONTRACT:` line in `Database`'s class comment (review fixes lead (small)); re-check none |
| T1–T5 | cpp-reviewer | each test checks its AC; any test that cannot fail | facade lock not observable; concurrent `received()` not read; char types and Row subscript unchecked; float shortest form; double/int64/optional mismatch; move assignment; plan D5 example; conformance failure vs unmatched (minor) | tests added (review fixes lead (small)); plan D5 example fixed; facade lock and conformance minor accepted with reasons (above, and AC-2 unit tests check `matched` both ways); re-check none, reader thread now loops until writers finish |
| D1 | cpp-reviewer | docs match code, §8 rows | rule 13 `recorder`, rule 16 missing, record wording, README feature list, tests/README decision, spec §2.1 body | all fixed; re-check none |

## Sub-agent runner
`flash` pointed at a model agy no longer offers; on the user's choice it now names `gemini-4-hydrogen-medium` (commit `chore(agent)` on this branch). `argon` is still broken: KI-068.
