# Plan 030-01: atugcc::backend 구조와 첫 시스템 Database

Spec: [/docs/specs/030_01_backend_database.md](/docs/specs/030_01_backend_database.md) (approved 2026-12-04). Branch `feature/030-01-backend-database`.

## Design decisions (the spec left these to the plan)
- **D1 Column access is checked**: `Row` has no `operator[]`. `Row::get<T>(i)` is the only access; `T` may be `std::optional<U>` (NULL → `nullopt`, otherwise `get<U>`). A column index out of range returns the new error value **`NoSuchColumn`** (the caller fixes its index: §5a rule 18). Spec §2.1 and AC-3 get this value in the spec History.
- **D2 Moved-from `Database`**: `query` and `execute` on it return `ConnectFailed` (the object holds no connection). No UB.
- **D3 `Param`** (implicit constructors): `std::string_view`, `const char*`, `const std::string&` (through string_view); integral types except `bool` and character types (`std::integral` minus those, a constrained template); floating types; `bool` through a template constrained to `std::same_as<bool>` so a pointer never turns into `bool`; `std::nullptr_t` → NULL. Text: integers and floats with `std::to_chars` (shortest round-trip), bool `true`/`false`. Any other pointer does not compile (compile-fail `param_pointer`).
- **D4 `Row::get<T>`** (header, inline templates): integral (not bool) and floating with `std::from_chars`, whole text consumed, else `TypeMismatch` (range errors too); `bool` accepts `t f true false 1 0`; `std::string` copies; NULL → `NullValue` unless `T` is `std::optional<U>`.
- **D5 `DatabaseScript`** (public header `database_script.hpp`): `expectQuery(sql, params, QueryResult)`, `expectExecute(sql, params, affected)`, `expectFailure(sql, params)`, `received()` (a copy of `std::vector<ReceivedStatement>`), `clear()`. An expectation matches when the SQL text and every parameter text are equal; the first matching one answers, and it can answer again. The script has its own mutex: two `Database`s may share it, and a test may read `received()` while another thread queries. `ReceivedStatement { kind (Query/Execute), sql, params (vector<optional<string>>), matched }`, `operator==`, `toString` → `query("SELECT 1", ["42", NULL])` (deterministic; every parameter is text, so it is quoted; `NULL` for null; ` -> unmatched` when no expectation answered).
- **D6 Answering is backend-only**: the scripted backend calls `DatabaseScript::answer(core::PassKey<detail::BackendAccess>, ...)`; `detail::BackendAccess` lives in `src/backend/backend_access.hpp` (not installed), as in the engine (060-01-01). Compile-fail `script_answer_outside`.
- **D7 Backend interface** `atugcc::backend::detail::DatabaseConnection` in `src/backend/database_connection.hpp`: virtual destructor, `query(sql, params)`, `execute(sql, params)` (2 functions; spec §2.2 "3 or fewer"). Params arrive as `std::span<const Param>`.
- **D8 Facade** `src/backend/database.cpp`: `Impl { std::mutex; std::unique_ptr<detail::DatabaseConnection>; core::Logger* logger; }`; `create` checks the config (`Scripted` needs `script`, else `InvalidConfig`), `switch` on the backend (`Postgres` → `BackendNotBuilt` until 030-02), logs failures at `Warn` to `config.logger` only, never the connection string. `availableBackends()` = `{Scripted}`.
- **D9 CMake**: `src/backend/CMakeLists.txt`, target `atugcc_backend` STATIC, PUBLIC `atugcc_core`, module file set `modules/atugcc/backend.cppm`; option `ATUGCC_BACKEND_DATABASE_BACKENDS` (default `scripted`; a value other than `scripted` is a configure error that names 030-02 for `postgres`). Root: `add_subdirectory(src/backend)` after `src/engine`, `install(TARGETS ... atugcc_backend ...)`.
- **D10 Tests**: `tests/backend/test_backend_error.cpp`, `test_database.cpp` (create, scripted, `Param`, `Row::get`, moved-from, threads for AC-6), `database_conformance.cpp` (`TEST_P` over `availableBackends()`: every backend answers a scripted or real `SELECT` the same; the scripted instance gets a script), `tests/modules/test_backend_module.cpp`; header check: a `BackendHeaders` test in `tests/engine/test_engine_headers.cpp` over `include/atugcc/backend` (reuses its classifier); compile-fail `param_pointer`, `script_answer_outside`; scenario `tests/scenario/scenario_database_scripted.cpp`.

## Files
- [NEW] `include/atugcc/backend/error.hpp`, `database.hpp`, `database_script.hpp`
- [NEW] `src/backend/CMakeLists.txt`, `error.cpp`, `database.cpp`, `database_script.cpp`, `database_connection.hpp`, `backend_access.hpp`, `backends/scripted_database.cpp`
- [NEW] `modules/atugcc/backend.cppm`
- [MODIFY] `CMakeLists.txt` (add_subdirectory, install), `tests/CMakeLists.txt`
- [NEW] tests listed in D10; [MODIFY] `tests/engine/test_engine_headers.cpp`
- [MODIFY] docs: `.agent/rules/impl.md` §5, `README.md`, `tests/README.md`, `docs/known_issues.md`, spec History (D1)

## Units

| Unit | File | Change (what, where, AC) | Check | Risky | Author | Reviewer | Tokens (in / out) | Status |
|---|---|---|---|---|---|---|---|---|
| U1 | `include/atugcc/backend/error.hpp`, `src/backend/error.cpp` | `BackendError` (7 values with D1), `Expected`, `toString` (AC-1, AC-3) | `grep -c` of the 7 names in both = 7 each | yes (public header)  | lead (small) | codex luna: none (with U2) | — | done |
| U2 | `include/atugcc/backend/database.hpp` | `DatabaseBackend`, `Param` (D3), `Row` + `get<T>` (D1, D4), `QueryResult`, `DatabaseConfig`, `Database` declaration (D2) (AC-1, AC-3, AC-4) | build `atugcc_backend` after U5; names in spec §2.1 | yes  | agy flash | codex luna: none; then 1 finding on U5 fixed here (CONTRACT line), Clang aggregate defaults `{}` (lead) | 44k / 13k | done |
| U3 | `include/atugcc/backend/database_script.hpp`, `src/backend/database_script.cpp`, `src/backend/backend_access.hpp` | D5, D6 (AC-2) | build; `grep -c "PassKey<detail::BackendAccess>"` = 1 in the header | yes (lock, public header)  | agy flash | codex luna: none | 45k / 7k | done |
| U4 | `src/backend/database_connection.hpp`, `src/backend/backends/scripted_database.cpp` | D7; scripted connection over a `DatabaseScript&` (AC-2) | build | no  | agy flash | cpp-reviewer: none; includes changed to the target include path (lead) | 54k / 4k | done |
| U5 | `src/backend/database.cpp` | D8, D2 (AC-1, AC-6) | build | yes (lock, lifetime)  | agy flash | codex luna: move vs call race → CONTRACT in database.hpp (review fixes lead (small)), re-check none | 44k / 5k | done |
| U6 | `src/backend/CMakeLists.txt`, root `CMakeLists.txt`, `modules/atugcc/backend.cppm` | D9 (AC-7, AC-8) | configure + build both presets | no  | lead (small) | cpp-reviewer: none | — | done |
| T1 | `tests/backend/test_backend_error.cpp`, `tests/backend/test_database.cpp` | D10 unit tests for AC-1..AC-4, AC-6 | `--gtest-filter=Backend*:Database*` | no  | agy flash | cpp-reviewer: 7 gaps → review fixes lead (small), re-check none | 69k / 13k | done |
| T2 | `tests/backend/database_conformance.cpp` | AC-5 | ctest | no  | agy flash | cpp-reviewer: minor (accepted, testrecord) | 130k / 10k | done |
| T3 | `tests/modules/test_backend_module.cpp`, `tests/engine/test_engine_headers.cpp` | AC-7 | ctest | no  | agy flash | cpp-reviewer: none; module test assertion fixed (lead, plan D5) | 58k / 8k | done |
| T4 | `tests/compile_fail/param_pointer.cpp`, `script_answer_outside.cpp`, `tests/CMakeLists.txt` | AC-4, D6; wiring of T1–T5 | `--label unit` | no  | lead (small) | cpp-reviewer: none | — | done |
| T5 | `tests/scenario/scenario_database_scripted.cpp` | spec Assumption 14 | `--label scenario` | no  | agy flash | cpp-reviewer: none; raw-string delimiter fixed (lead) | 66k / 8k | done |
| D1 | `.agent/rules/impl.md`, `README.md`, `tests/README.md`, `docs/known_issues.md`, spec History | spec §8 (AC-9) | `lint_docs.py` | no  | lead | cpp-reviewer: 6 findings fixed, re-check none | — | done |
