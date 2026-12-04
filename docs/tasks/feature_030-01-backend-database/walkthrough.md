# Walkthrough 030-01: atugcc::backend 구조와 첫 시스템 Database

## Result
- New layer `atugcc::backend` (target `atugcc_backend`, STATIC, depends on core only; module `atugcc.backend`). Rules: [impl.md](/.agent/rules/impl.md) §5b.
- First system `Database` ([database.hpp](/include/atugcc/backend/database.hpp)): `create(DatabaseConfig)`, `availableBackends()`, `query` and `execute` with positional `Param`s (`$1..$n`, no SQL concatenation API), results as text (`Row::get<T>` with `NullValue`, `TypeMismatch`, `NoSuchColumn`), errors as `BackendError`. Safe from several threads (one statement at a time). Connection string and parameter values are never logged.
- Always-built `scripted` backend: a `DatabaseScript` holds the expected statements and answers, and records what it received (`received()`, `toString`); answering takes a `PassKey` only the backend can make.
- Backend interface `detail::DatabaseConnection` (2 functions) in `src/backend/`; 030-02 adds the Postgres connection behind it.

Evidence: [testrecord.md](testrecord.md) (Windows and Linux 80/80, TSan clean).

## Follow-ups
- KI-066 (DEFERRED): transactions, prepared statements, async queries, connection pool.
- KI-067 (DEFERRED): engine `RecordedCall` and backend `ReceivedStatement` are two record types.
- KI-068 (OPEN): `argon` alias in `subagent_run.py` names a model agy no longer offers.
- 030-02: thread and conformance tests against Postgres under TSan (the facade lock is not observable with the scripted backend; testrecord AC-6).

## Units
No `lead (fallback)` units. `flash` now names `gemini-4-hydrogen-medium` (user choice, separate commit on this branch). Review fixes by the lead: U5 `CONTRACT` line, test additions after the T1–T5 review, Clang aggregate defaults in the public headers, two test-only errors in agy output (raw string delimiter, one wrong assertion).
