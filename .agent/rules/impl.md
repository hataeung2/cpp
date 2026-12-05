---
trigger: model_decision
description: When composing the code
---

# Implementation & Development Rules (C++ Library/Framework — atugcc)

## Core
Every agent follows this section: the lead (`lint_docs.py --boot` prints it) and every sub-agent (`subagent_run.py` attaches it).
- C++23 (`cxx_std_23`), C++20 minimum. Code builds without warnings on MSVC and Clang 20.
- C++ names: types `PascalCase`; functions and methods `camelCase` (`addEntry`; exceptions: `naming_check.py`); members `snake_case_`; constants `kPascalCase`; namespaces `lowercase`. Python scripts use `snake_case`.
- Use: `#pragma once`; `static_cast` / `std::bit_cast`; `concept` / `requires`; `std::format`; `std::expected` / `std::optional` for expected failures.
- Never: `using namespace std;` at file or namespace scope; C casts or `void*`; SFINAE where a concept fits; `fmt` in new code; an empty `catch`; `#ifdef _WIN32` scattered through sources; a third-party header in `include/`; an external library outside a backend interface; a macro without a `// MACRO:` reason; dead or commented-out code.
- Paths: project-relative only in committed files, never `C:/`, `Z:/` or a user home. No secrets or connection strings in code; do not open `.env` or credential files.
- Build and test only through `py -3 .agent/scripts/build.py --preset <p>` (Linux `python3`), never an ad-hoc `cmake`.
- Constraints on an API: make misuse not compile, else make it safe, else return an error; a comment-only ban needs "CONTRACT: <why>" (§1a).
- Change only what the task names. Unclear: ask, do not guess.
- Read more when you touch: API constraints → §1a; C++ modules → §2a; a backend → §5; `docs/cpp_evolution/` → §6; tests → [test.md](/.agent/rules/test.md) §2; lessons → [lessons/README.md](/lessons/README.md).

## 1. Code Quality & Style
* **Strong typing**: no unconstrained templates; prefer `concept`/`requires` constraints over `enable_if`.
* **Macros**: use `constexpr`, `inline`, `concept` or templates where they can replace a macro.
* **Modularity & DRY**: Keep each file focused on a single responsibility. Extract reusable logic when code exceeds ~150 lines. Prevent duplication.
* **Naming**: Core. Function names: user decision 2026-10-28, applies to every public and internal function, concept requirements included (`onEvent`). Check: `py -3 .agent/scripts/naming_check.py` exits 0.
* **No unused code**: remove unreferenced variables and includes after implementation.
* **Modern C++ Attributes**: Use `[[nodiscard]]`, `[[maybe_unused]]`, `[[deprecated]]` where appropriate.

## 1a. Mistake-proof API (spec [090-15](/docs/specs/090_15_mistake_proof_rule.md))
People make mistakes (user decision 2026-11-19), so a constraint on a public API is enforced by the highest level that can hold it. Pick from the top; a reviewer asks whether a higher level was possible (delegation.md §8).
1. **Misuse does not compile.** Tools: `core::PassKey<Owner>` (only `Owner` can call), `enum class`, owning types, `concept` / `requires`, deleted functions; prove it with a compile-fail check ([test.md](/.agent/rules/test.md) §2). Example: `Recorder::add` takes `PassKey<detail::BackendAccess>`, so only a backend records (060-01-01).
2. **Misuse is safe: define the behaviour.** Hand out copies instead of references, restore state with `core::ScopeExit`. Example: the Recorder listener may replace itself while it runs; the new listener stays (060-01-01).
3. **Misuse is reported: return an error.** `Expected<T>` with an error value the caller has to look at. Example: `EngineError::NotOnMainThread`.
4. **Only when 1–3 cannot hold: a comment with a reason.** On the comment line or the line above: `CONTRACT: <why levels 1–3 do not work>`. Example: [logger.hpp](/include/atugcc/core/logger.hpp) "do not call `log()` from a signal handler" (a signal context cannot be detected portably).

Check: `py -3 .agent/scripts/contract_check.py` (run by the docs gate, ERROR) reports
- a ban phrase in a comment in `include/` or `modules/` (`must not`, `must never`, `do not call`, `don't call`, `never call`, `must only`, `only call`, `하지 마`, `부르지 마`, `금지`) without `CONTRACT:` on that line or the line above; a sentence that only describes the design is reworded instead (`core knows no engine concepts`);
- `namespace atugcc…::detail` opened in `lessons/`, `sample/`, `tests/` or `main.cpp`: such code could forge a `PassKey` friend.

The check covers only the floor: wording outside the list and the choice of level are the review's job.
Expectation: this stops mistakes, not malice. Code in the same process can still get through (`reinterpret_cast`, explicit-instantiation access tricks); a trust boundary is a process boundary (070-05 public playground, L11 plugins).

## 2. Cross-Platform Compatibility
* **Primary Targets**: Windows (MSVC — Visual Studio 2026) + Linux (Clang 20 with libstdc++ 14, spec 070-13).
* **Platform branches**: use platform abstraction layers or CMake-based conditional compilation.
* **`std::format`**: the build system provides `fmt` as a fallback only if the compiler's `<format>` is incomplete.

## 2a. C++20 Modules (spec 070-13)
* **Always on**: every preset scans for modules (`CMAKE_CXX_SCAN_FOR_MODULES=ON`); `CMakeLists.txt` refuses a configure with scanning off. Any source may `import`.
* **Names and files**: module `atugcc.<area>` (dotted), partitions for sub-parts (`atugcc.core:log`); public interface units in `modules/atugcc/<area>.cppm`, added to the area's library target as `FILE_SET CXX_MODULES` (`BASE_DIRS modules`).
* **Wrapper first**: a module's global module fragment includes the area's public headers and exports their public names with `using` declarations ([`core.cppm`](/modules/atugcc/core.cppm)). The headers stay the source of truth; a new public name in a header is added to the module's export list in the same change. Free operators and functions found only by ADL are exported by name.
* **Includes before imports**: in one source file every `#include` comes before every `import`.
* **No macros through modules**: a module cannot export a macro; code that needs one includes the header that defines it.
* **Lesson modules** (spec 070-14): a lesson may list `.cppm` interface or partition units in its `sources` (the entry point, the first source, stays a `.cpp`); its module names are `<lesson id>` or start with `<lesson id>.` (`modules.geometry`); [`lessons/CMakeLists.txt`](/lessons/CMakeLists.txt) puts the `.cppm` files into the lesson target's `CXX_MODULES` file set. Units (`lessons/units/`) cannot hold modules (KI-039).
* Header units (`import "x.hpp";`) and `import std;` are not used (CMake does not support header units; `import std` is KI-036).

## 3. Agent Behavior & Scoping
* **Scope**: no refactoring outside the task scope without the user's permission (Core).
* **Verify Before Completing**: Always self-verify syntax and build correctness before reporting completion (ensure no missing includes, proper namespace usage, etc.).
* **Ask before guessing**: when requirements are ambiguous, an architecture decision is unclear or a breaking change may occur, STOP and ASK the user.

## 4. Error Handling & Stability
* **Errors**: a caught exception is logged, rethrown, or converted to a `std::expected`/`std::optional` return value (Core forbids the empty `catch`).
* **Exceptions**: reserved for truly exceptional situations; expected failure paths return `std::expected<T,E>` or `std::optional<T>`.

## 5. Dependencies & Pluggable Backends
* **All external dependencies** (pqxx, database drivers, network libs, GLFW, graphics APIs, etc.) MUST be wrapped behind an interface, a **pluggable backend**, so they can be swapped.
* **Pattern**: Define a concept or pure abstract interface in `include/atugcc/` (`include/atugcc/backend/` for Phase 3), and the concrete backend in `src/backends/` (engine backends: `src/engine/backends/`).
* **Naming**: the word *adapter* is reserved for the GoF Adapter pattern (task 022-02). Do not name a backend layer, namespace or directory "adapter" (user decision 2026-10-29).

### 5a. Engine backends (spec [060-01](/docs/specs/060_01_engine_backends.md), [060-01-01](/docs/specs/060_01_01_system_contracts.md))
Every engine system (060-02 onwards) follows these rules. `atugcc::backend` follows the subset in §5b.
The engine knows no Tracer. Its flow is recorded in one place, a `Recorder` ([recording.hpp](/include/atugcc/engine/recording.hpp)); the Tracer (`atugcc::pattern::viz`, outside the layers) is an optional view that outside code attaches to the recorder's listener. The log carries failure diagnostics only, never the flow.
1. **Layers**: `core` ← `libs` ← `engine` (`atugcc_engine`). The engine uses core and libs, never the other way.
2. **Facade**: one public class per system (`Window`, `Renderer`, `Input` …) in `include/atugcc/engine/<system>.hpp`; move-only; `static Expected<Facade> create(const <System>Config&)` with `Expected` from [`error.hpp`](/include/atugcc/engine/error.hpp). The facade holds its backend through PIMPL (`std::unique_ptr<Impl>`). A new public name goes into [`engine.cppm`](/modules/atugcc/engine.cppm) in the same change.
3. **Backend interface**: a pure abstract class in `src/engine/<system>_backend.hpp`; never in a public header. Backend types never appear as template arguments of public API.
4. **Backend implementation**: `src/engine/backends/<name>_<system>.cpp`. Third-party headers are included only there; C handles (`GLFWwindow*`) are held by a `std::unique_ptr` with a custom deleter.
5. **Choosing**: `<System>Config::backend` is an enum whose values are always declared; a value not built in makes `create` return `BackendNotBuilt`; `availableBackends()` returns the built ones. No global backend registry.
6. **Headless**: every system has a `headless` backend, always built: no window, no GPU, deterministic (time advanced by the caller, no addresses or wall-clock time in output). It records each boundary call it receives as a `RecordedCall` in the config's `Recorder` (none when `.recorder` is `nullptr`) through `detail::BackendAccess::record` ([backend_access.hpp](/src/engine/backend_access.hpp)); only `toString` makes text. Other backends may record too when given a `Recorder`. It takes input injected by the caller. Tests compare `RecordedCall`s, text-playground lessons print `toString`; tests, CI and those lessons run on it.
7. **Boundary granularity**: a backend call happens a few times per frame (event pump, swap, one submitted batch of draw commands), never per element (entity, vertex, key).
8. **Threads**: window, input and RHI backends are used only on the thread that called `create`; another thread gets `NotOnMainThread` (debug and release).
9. **Dependencies**: a vcpkg manifest feature plus `find_package`, linked `PRIVATE` to `atugcc_engine`; option `ATUGCC_ENGINE_<SYSTEM>_BACKENDS` (e.g. `headless;glfw`), default `headless` only. A platform a backend does not support refuses that option at configure time.
10. **Naming**: no "adapter" (above).
11. **Resource handles**: resources a backend owns are referred to by `Handle<Tag>` (index + generation, L02 slot map in `libs/`), never by pointer; a handle to a destroyed resource is an error, not UB.
12. **App and phases** (implemented by 060-02): systems are initialised in the order they are added to `App` and shut down in reverse. The phases are fixed: `Startup` once, then each frame `FixedUpdate` (0 or more times, fixed time step with an accumulator) → `Update` → `Render`, then `Shutdown` once; `addStep(Phase, name, fn)` inserts a function, and steps in one phase run in the order added. `runFrames(n)`, `run()`, `describeSteps()` (deterministic text).
13. **Config structs**: `<System>Config` is an aggregate written with designated initializers; every member has a default; a value `create` rejects returns `InvalidConfig`. Every config has `core::Logger* logger = nullptr` and `Recorder* recorder = nullptr`; both are non-owning, and the logger and recorder outlive the system.
14. **Interface size**: one backend interface per system, aiming at 20 functions or fewer; more needs a reason in that task's spec Assumptions.
15. **Log**: a system logs only to its config's `logger`; with `nullptr` it writes no log and reports failures through the `Expected` error value only. It never falls back to `Logger::global()` (that one turns on the crash dump and creates `log/` when first used).
16. **Dependencies between systems**: passed at `create` as non-owning pointers in the config (`RendererConfig{.window = &window}`); a required one that is `nullptr` returns `InvalidConfig`. The pointed-to system outlives the one that uses it: add it to `App` first, since `App` shuts down in reverse (rule 12). No service locator, no singletons.
17. **Conformance test**: per system one contract test, `tests/engine/<system>_conformance.cpp`, a value-parameterized GoogleTest (`TEST_P`, `INSTANTIATE_TEST_SUITE_P`) over every backend in `availableBackends()`. A real backend that cannot start where there is no display calls `GTEST_SKIP()` with the reason; headless always runs.
18. **Error values**: a value joins `EngineError` only when a caller acts differently on it. The details (which field, the backend's message) go to the log (rule 15).
19. **Module test**: every public name in an engine header (except members that take a `core::PassKey` and `detail` names, which user code cannot use by design) is used at least once in [`test_engine_module.cpp`](/tests/modules/test_engine_module.cpp), which only does `import atugcc.engine;`, so a name missing from `engine.cppm` fails to compile.

### 5b. Backend layer `atugcc::backend` (spec [030-01](/docs/specs/030_01_backend_database.md))
Systems outside the engine that wrap an external service (first: `Database`). The §5a rules apply with these differences:
- **Layers**: `core` ← `libs` ← `backend` (`atugcc_backend`). `backend` and `engine` never use each other; the backend has its own `BackendError` and `Expected` (`include/atugcc/backend/error.hpp`).
- **Applied from §5a**: 2 facade (`include/atugcc/backend/<system>.hpp`), 3 interface (`src/backend/<system>_connection.hpp`, namespace `detail`), 4 implementation (`src/backend/backends/<name>_<system>.cpp`), 5 choosing, 9 dependencies (option `ATUGCC_BACKEND_<SYSTEM>_BACKENDS`), 10 naming, 13 config structs (no `recorder`: the scripted backend takes `script` instead), 14 interface size, 15 log, 16 dependencies between systems (when a backend system needs another), 17 conformance test (`tests/backend/<system>_conformance.cpp`), 18 error values, 19 module test (`import atugcc.backend;`, [test_backend_module.cpp](/tests/modules/test_backend_module.cpp)).
- **Rule 6 becomes `scripted`**: every system has a backend that is always built, has no external dependency and is deterministic: the caller scripts the answers in a `DatabaseScript`, which also records every statement the backend sent (`received()`, `toString`). Answering takes `core::PassKey<detail::BackendAccess>` (`src/backend/backend_access.hpp`). Tests, CI and lessons run on it.
- **Not applied**: 7 boundary granularity (one statement is one boundary call), 8 main thread (a facade is safe from several threads: a mutex serialises calls), 11 handles, 12 app and phases.
- **Secrets**: a connection string or a parameter value is never logged (it may hold a password).
- **Real backends** (spec [030-02](/docs/specs/030_02_postgres_backend.md), first: `postgres`): a backend that needs a vcpkg feature is selected before `project()` in the root `CMakeLists.txt` (the vcpkg feature is chosen there); its third-party library links `PRIVATE` to `atugcc_backend` and a `PRIVATE` compile definition (`ATUGCC_BACKEND_<NAME>`) is the only switch the facade sees. Its tests read the server from an environment variable (`ATUGCC_TEST_PG_CONNECTION`) and `GTEST_SKIP()` with the reason when it is unset, so CI runs without a server. A demo or test never holds a connection string in code.

## 6. C++ Standard Version Documentation
* When introducing a C++20/23 feature that replaces a pre-C++20 pattern:
  * **Main code**: Uses the latest standard (C++20/23).
  * **Reference docs**: Where noted in the spec, provide a `docs/cpp_evolution/` file showing pre-C++17 → C++20 → C++23 progression for educational purposes.
  * Format: `docs/cpp_evolution/<feature_name>.md` (Korean) and `docs/cpp_evolution/<feature_name>.en.md` (English) with side-by-side comparisons, plus a row in both index pages `docs/cpp_evolution.md` and `docs/cpp_evolution.en.md` (spec 090-07). The two files have the same headings and code blocks; each links to lessons and pages in its own language (`README.md` / `README.en.md`). `lint_docs.py` warns about a missing or differently shaped pair.

## 7. Build & Configuration
* **CMake Targets Only**: Use `target_compile_options`, `target_include_directories`, `target_link_libraries`. Do NOT set global `CMAKE_CXX_FLAGS` directly.
* **Configuration values**: database connection strings, file paths and API keys come from CMake options, environment variables or config files.
* **Links**: documentation links and internal project references are relative from the project root (Core).
