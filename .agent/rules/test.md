---
trigger: model_decision
description: When testing the code or verifying changes
---

# Agent Rule: Testing Guide (atugcc — C++ Library/Framework)

## 1. When to Test
You MUST run the tests below before reporting a task as complete and before writing `walkthrough.md`.

## 2. C++ Testing (GoogleTest)
- **Framework**: GoogleTest (GTest) + Google Mock (GMock).
- **Lesson tests** (a lesson with `gtest = true`, spec 070-15) are learning material: they get the lesson labels (`lesson`, `long`), never `unit`, `scenario` or `probe`, and do not count as a task's unit or scenario tests.
- **Location**: `/tests/`, organized by module:
  - `tests/core/`: core module tests (ring_buffer, timestamp, memory_dump, logger, error)
  - `tests/pattern/`: design pattern and visualizer tests
  - `tests/backend/`: backend/interface tests ([impl.md](/.agent/rules/impl.md) §5)
- **File naming**: `test_<module_name>.cpp` (e.g., `test_ring_buffer.cpp`). New files are picked up by [`tests/CMakeLists.txt`](/tests/CMakeLists.txt).
- **Test kinds** (spec 040-02). Every CTest test under `tests/` carries exactly one of these labels; lessons label theirs `lesson` (and `long`).

  | Kind (label) | What | Where | CTest name |
  |---|---|---|---|
  | `unit` | one component, one behaviour | `tests/<module>/test_<name>.cpp`, all in `atugcc_tests` | `AllTests` (one process for all) |
  | `scenario` | one user flow through public headers only, in steps: two or more components, or one component's whole life (set up → use → tear down) | `tests/scenario/scenario_<flow>.cpp`, in `atugcc_scenarios` | `scenario.<Suite>.<Name>`, one process per scenario |
  | `probe` | needs a process to crash, be killed, be re-run or get a special environment; a script or CTest property checks the result | a probe program in `tests/<module>/` (+ `check_*.py`) | its own name (`CrashDump`, `LogMap`, …) |

  Pick `scenario` when the flow sets process-wide state (`configureLogBuffers`, `ATUGCC_TRACE_OUT`, the crash dump target): each scenario starts in a fresh process. Pick `probe` when the check needs a process to end abnormally or to start again.
- **Scenarios**: write the steps with `atugcc::test::Scenario` ([`tests/scenario/scenario.hpp`](/tests/scenario/scenario.hpp)): `s.step("<what happens>", [&] { ... })`. A fatal failure (`ASSERT_*`) skips the remaining steps; failures name the step; `s.workDir()` is a fresh directory per scenario. `HasFatalFailure()` sees the calling thread only: join threads inside the step that starts them and assert on the scenario thread. Add the file to the `atugcc_scenarios` list in [`tests/CMakeLists.txt`](/tests/CMakeLists.txt). Do not run `atugcc_scenarios` directly without `--gtest_filter`: the scenarios would share one process. Pattern tasks (021–024) and engine tasks (Phase 6) add at least one scenario besides their unit tests. How-to for people: [`tests/README.md`](/tests/README.md).
- **Compile-fail checks** (spec 010-11): an AC of the form "this must not compile" gets a file `tests/compile_fail/<name>.cpp` with one `// FORBIDDEN:` line and `atugcc_compile_fail(<name> "<MSVC wording>|<Clang wording>")` in [`tests/CMakeLists.txt`](/tests/CMakeLists.txt); the check passes only when the build fails with that error and every error in the file is on the `FORBIDDEN` line. Evidence includes one run with the `FORBIDDEN` line replaced by a comment (the test fails with `built`). How-to: [`tests/README.md`](/tests/README.md).
- **Execution**: always through a preset ([config.md](/.agent/rules/config.md)).
  ```text
  py -3 .agent/scripts/build.py --preset <preset> --target atugcc_tests --gtest-filter "<Suite>.*"   # one unit's check
  py -3 .agent/scripts/build.py --preset <preset> --label scenario                                   # one kind (unit, scenario, probe, lesson)
  py -3 .agent/scripts/build.py --preset <preset> --test                                             # full suite (task gate)
  ```
  `build.py` sets up MSVC on Windows and runs Linux presets in WSL ([config.md](/.agent/rules/config.md) §1). The filtered run goes through ctest too, so it works on every preset that builds `atugcc_tests`, sanitizer presets included.
- **Guidelines**:
  - Test both happy path and edge cases (nullptr, overflow, concurrency, empty containers).
  - Use `EXPECT_*` for non-fatal assertions, `ASSERT_*` only when continuation is meaningless.
  - Test thread safety where applicable (`std::latch`/`std::barrier` to line up threads in setup).
  - A test that mirrors the implementation or cannot fail does not count as evidence.

## 3. Build Verification
- Build with a preset before testing. Never configure ad hoc (`cmake -S . -B build`): add a preset instead ([config.md](/.agent/rules/config.md)).
- **Zero Warnings Policy**: enforced by the build: every preset sets `ATUGCC_WARNINGS_AS_ERRORS=ON` on top of `/W4` (MSVC) and `-Wall -Wextra` (Clang) from [`CMakeLists.txt`](/CMakeLists.txt). A warning fails the build.

## 4. Compiler and Sanitizer Matrix
Every code change passes the full suite on:
- **MSVC** (Visual Studio 2026): `windows-x64-debug`.
- **Clang 20** (libstdc++ 14): `linux-x64-debug` (WSL or a Linux host).

Risky units ([delegation.md](/.agent/rules/delegation.md) §3) add sanitizer runs:
- lifetime, casts, memory layout, signal handlers: `linux-x64-asan` (ASan + UBSan);
- atomics, locks, threads: `linux-x64-tsan`.

CI ([config.md](/.agent/rules/config.md) §6) runs the full `linux-x64-debug` suite and the docs gate on every push to `main` and `feature/**`. MSVC and the sanitizer presets run only locally.

If a configuration is not reachable in the session, say so in `testrecord.md` and register the gap in [`docs/known_issues.md`](/docs/known_issues.md).

## 5. Acceptance Criteria Evidence
- Expected results come from the spec's **Acceptance Criteria** table, not from the tests written alongside the code.
- `testrecord.md` holds one row per `AC-n`: criterion, evidence (test name, command, or manual check), result.
- An AC with no evidence blocks completion.

## 6. Post-Test Actions
- **Test report**: run evidence with `--report` (`build.py --preset <p> --test --report`). It writes `out/test-reports/<preset>/<time>/` (JUnit per ctest step, gtest JSON per program, `report.md` summary) even when tests fail. Reports are local and not committed: copy the command and `report.md`'s numbers and failure list into `testrecord.md`. A run made without build.py can be summarised with `py -3 .agent/scripts/test_report.py <DIR>` ([`tests/README.md`](/tests/README.md)).
- **`testrecord.md`** (`/docs/tasks/feature_NNN-SS-<slug>/testrecord.md`), for each test run:
  - Test name / description
  - Expected result
  - Actual result
  - Status (Pass / Fail)
  - Error output and retry attempts if it failed
  - The AC evidence table (§5)
- **`walkthrough.md`**: the final outcome only, referring to `testrecord.md` for details.
- **On failure**: diagnose, fix, re-run, and log the retry in `testrecord.md`. Do not complete the task until tests pass.
- **Non-blocking findings**: register them in [`docs/known_issues.md`](/docs/known_issues.md) and refer to them by `KI-` id.
- **Docs gate**: `py -3 .agent/scripts/lint_docs.py` exits 0 (links, machine paths, todo grammar, spec approval state, KI ids, lesson manifests). The todo and KI checks read the archive and deferred files too; a KI or DONE task outside the file of its status is a WARN (run `archive_docs.py`), a DEFERRED KI without a revisit condition is an ERROR. Every `.agent/rules/*.md` has a valid `trigger` (`always_on`, `model_decision` with a `description`, `glob` with `globs`, `manual`); at most one `always_on` rule, its body 1 KiB or less (WARN above: Antigravity loads it in every conversation); every `model_decision` rule is linked from the trigger table in `docs/agent_start_prompt.md` (spec 090-09). Skills: each folder in `.agent/skills/` has a `SKILL.md` with only `name` (the folder name: lower-case letters, digits, `-`, at most 64) and `description` (at most 1024 characters), a body of 4 KiB or less (WARN above); its generated copies in `.claude/skills/` and `.agents/skills/` match it, and a copy without a source is an ERROR (`sync_skills.py --check`, spec 090-10). The size and count limits are not part of the gate: `--boot` shows them as a `BUDGET:` line (spec 090-08). Links and machine paths are checked in top-level files and under `docs/`, `.agent/`, `.claude/`, `.codex/`, `.github/` and `lessons/` (machine paths also in `.yml` files, spec 090-14). Changes to `.agent/scripts/`, `.claude/hooks/`, `.codex/hooks/` or `.githooks/` also pass `py -3 .agent/scripts/test_agent_scripts.py`.
- **Naming gate**: `py -3 .agent/scripts/naming_check.py` exits 0 (no snake_case function names, impl.md §1).
- **On success**: only then move the task state in `agent_todo.md`.
