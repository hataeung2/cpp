---
id: 030-03
title: libpqxx from vcpkg or system packages — Windows configure with ATUGCC_ENABLE_PQXX=ON
depends_on: []
unblocks: [030-02]
approved: 2026-12-04
---

# Spec 030-03: libpqxx from vcpkg or system packages

## 0. Assumptions (please review)

| # | Decision | Rejected alternative | Why |
|---|---|---|---|
| 1 | New task 030-03 for the build fix only; 030-02 stays the pqxx backend behind the 030-01 interface | Start 030-02 now | 030-02 needs 030-01 (backend interface) first; the user only needs configure to work now |
| 2 | libpqxx comes from `find_package(libpqxx CONFIG)`, target `libpqxx::pqxx`; FetchContent of libpqxx 7.9.2 is removed | Keep FetchContent and point it at a vcpkg `libpq` | With FetchContent, libpqxx's own CMake still looks for libpq through `FindPostgreSQL` or pkg-config; on Windows that fails today (no pkg-config). vcpkg's `libpqxx` brings libpq with it and needs no path |
| 3 | vcpkg manifest **feature** `pqxx` (`libpqxx` in it); `CMakeLists.txt` adds `pqxx` to `VCPKG_MANIFEST_FEATURES` before `project()` when `ATUGCC_ENABLE_PQXX=ON` | Put `libpqxx` in the default dependencies | With PQXX off (default), no configure should build libpq and OpenSSL (several minutes on first install) |
| 4 | `option(ATUGCC_ENABLE_PQXX ...)` moves above `project()` | Read the cache variable only | The manifest features must be chosen before `project()`; an `option()` there is the one place that reads it |
| 5 | Linux without vcpkg: system package `libpqxx-dev` (Ubuntu with the PGDG repository has 8.0.2); if it has no CMake config, `pkg_check_modules(libpqxx)` makes an `IMPORTED` target under the same name `libpqxx::pqxx` | Require vcpkg on Linux | `linux-base` keeps vcpkg optional (presets description); WSL has no vcpkg today |
| 6 | The committed `CMakePresets.json` keeps `ATUGCC_ENABLE_PQXX` **OFF** (user decision 2026-12-04); a developer turns it on in `CMakeUserPresets.json` (git-ignored) | Commit `ON` (the local working-tree change) | ON would make every preset (playground included) and CI install or require libpq, OpenSSL and libpqxx, for one manual demo (`postgres`, not `safe`). Revisit when 030-02 lands |
| 8 | A committed `CMakeUserPresets.example.json` at the root (user decision 2026-12-04) with `windows-x64-debug-pqxx` and `linux-x64-debug-pqxx` (configure and build presets, `ATUGCC_ENABLE_PQXX=ON`, no paths); a developer copies it to `CMakeUserPresets.json` | Only describe the user preset in the README | A copy is quicker and stays correct; names start `windows-`/`linux-` so `build.py` runs them on the right host ([config.md](/.agent/rules/config.md)). The example of KI-004 was removed for its machine paths; this one has none |
| 7 | The sample's connection string (`sample/sql_postgre.hpp`) is not touched | Move it to an environment variable here | Core rule "no connection strings in code" is a sample/backend matter: 030-02 reads the connection from configuration; noted as a KI (§6) |

## 1. Objective
Configure with `ATUGCC_ENABLE_PQXX=ON` fails on Windows: `Could NOT find PostgreSQL (missing: PostgreSQL_LIBRARY PostgreSQL_INCLUDE_DIR)`, then `Could NOT find PkgConfig`, from `_deps/pqxx-src/cmake/config.cmake:33`. libpqxx (FetchContent) needs a PostgreSQL client library (libpq), and the only hint is one machine's install path (KI-009). This task takes libpqxx with its libpq from vcpkg (Windows, and Linux with vcpkg) or from system packages (Linux without vcpkg), so the PQXX build works on any machine with no path in the repository. Closes KI-009.

## 2. Requirement Details

### 2.1 Public API Surface
None. No header in `include/atugcc/` changes.

### 2.2 Internal Implementation
- `vcpkg.json`: `"features": { "pqxx": { "description": "PostgreSQL (libpqxx)", "dependencies": ["libpqxx"] } }`.
- `CMakeLists.txt`:
  - `option(ATUGCC_ENABLE_PQXX ...)` above `project()`; if ON, `list(APPEND VCPKG_MANIFEST_FEATURES pqxx)` before `project()`.
  - The PQXX block: `find_package(libpqxx CONFIG QUIET)`; if not found, `find_package(PkgConfig REQUIRED)` + `pkg_check_modules(libpqxx REQUIRED IMPORTED_TARGET libpqxx)` and `add_library(libpqxx::pqxx ALIAS PkgConfig::libpqxx)`. If neither finds it, the error says what to install (vcpkg feature `pqxx`, or `libpqxx-dev pkg-config`).
  - FetchContent of libpqxx and the hard-coded Windows PostgreSQL include directory are removed.
  - `atugcc_sample` links `libpqxx::pqxx` instead of `pqxx`.
- `CMakeUserPresets.example.json` (Assumption 8): `version` 6, two configure presets inheriting `windows-x64-debug` / `linux-x64-debug` with `ATUGCC_ENABLE_PQXX=ON`, matching build presets. CMake never reads it under this name.

### 2.3 Platform Specifics
- Windows: vcpkg (bundled with VS via `VCPKG_ROOT`, or `ATUGCC_VCPKG_ROOT`) is already the toolchain; the `pqxx` feature installs `libpq` and `libpqxx` for `x64-windows`. vcpkg's applocal step copies the DLLs next to the exe.
- Linux: vcpkg if set, else system `libpqxx-dev` (+ `pkg-config`).

## 3. C++ Standard Evolution
N/A (build only).

## 4. Edge Cases
- [x] Thread safety / memory ordering — N/A, build only.
- [x] Resource lifetime / RAII / dangling views — N/A.
- [x] Platform differences (MSVC vs Clang) — §2.3; both platforms verified (AC-2, AC-3).
- [x] Template instantiation / concept constraints — N/A.
- [x] ODR — N/A.
- [x] Undefined behaviour — N/A.
- [x] Existing build trees configured with FetchContent `pqxx`: stale `PostgreSQL_*-NOTFOUND` cache entries do not matter to `find_package(libpqxx)`; verification uses `--fresh`.
- [x] libpqxx 8 (system, Linux) vs 7.x (vcpkg baseline): the sample uses only `connection`, `work`, `exec`, `row[...].as<T>()`, present in both.

## 5. Acceptance Criteria

| ID | Criterion | Verified by |
|---|---|---|
| AC-1 | With PQXX OFF (committed presets), configure on `windows-x64-debug` installs neither libpq nor libpqxx, and the full suite passes | `build.py --preset windows-x64-debug --fresh --test`; vcpkg install output lists no `libpq`/`libpqxx` |
| AC-2 | With PQXX ON, Windows configure succeeds and finds libpqxx from vcpkg (amended 2026-12-04: linking `atugcc_sample` is KI-065, owner 030-02) | `CMakeUserPresets.example.json` copied unchanged to `CMakeUserPresets.json`; `build.py --preset windows-x64-debug-pqxx --fresh`; `atugcc_sample` output |
| AC-3 | With PQXX ON, Linux (WSL, no vcpkg, `libpqxx-dev` installed) configure and build succeed | same copied file; `build.py --preset linux-x64-debug-pqxx --fresh` |
| AC-7 | `CMakeUserPresets.example.json` holds no machine path and the committed `CMakePresets.json` has `ATUGCC_ENABLE_PQXX` `OFF` | `lint_docs.py` machine-path check; `grep` |
| AC-4 | ~~`atugcc_sample postgres` on Windows connects to the PostgreSQL server in WSL and prints the row~~ moved to 030-02 (KI-065); checked on Linux instead: `atugcc_sample postgres` in WSL prints `User ID: 1, User Name: test` | run output |
| AC-5 | No PostgreSQL install path and no libpqxx FetchContent in `CMakeLists.txt` | `grep -c` = 0 for `PostgreSQL/17` and for `pqxx` inside `FetchContent_Declare` |
| AC-6 | Docs gate passes; KI-009 CLOSED | `lint_docs.py` exit 0 |

## 6. Out of Scope
- pqxx behind a backend interface, connection settings from configuration instead of code — 030-02 (after 030-01).
- Connection string in `sample/sql_postgre.hpp` — new KI, owner 030-02.
- Windows link of a target that uses libpqxx (DLL exports `std::string_view` members, LNK2005) — KI-065, owner 030-02.
- A CI job with PQXX ON — later, if 030-02 adds tests that need it.

## 7. Dependencies & Backends
libpqxx (BSD-3) and libpq (PostgreSQL licence) through vcpkg feature `pqxx` or system packages. Still used only by `sample/sql_postgre.hpp`; the backend interface is 030-02's.

## 8. Documentation Updates

| Document | Section | Change |
|---|---|---|
| [docs/guides/linux_build_setup.md](/docs/guides/linux_build_setup.md) | 4. (Optional) PostgreSQL dependency | `libpqxx-dev pkg-config` or vcpkg feature `pqxx`; how to turn the option on in `CMakeUserPresets.json` |
| [README.md](/README.md) | FetchContent line | pqxx now from vcpkg or system packages, not FetchContent |
| [README.md](/README.md) | Personal presets (`CMakeUserPresets.json`) | copy `CMakeUserPresets.example.json` to turn PQXX on |
| [docs/known_issues.md](/docs/known_issues.md) | KI-009 | CLOSED by 030-03; new KI for the sample connection string |
| [CMakeLists.txt](/CMakeLists.txt) | PQXX comment | where libpqxx comes from |

## 9. Technical Constraints
- Compiler: MSVC (VS 2026) / Clang 20 with libstdc++ 14 (Linux)
- CMake: 4.0+ (C++20 modules always on)
- C++ Standard: C++23 (C++20 minimum)

## 10. Context & References
- [CMakeLists.txt](/CMakeLists.txt) (vcpkg toolchain block, PQXX block, `atugcc_sample`)
- [vcpkg.json](/vcpkg.json), [vcpkg-configuration.json](/vcpkg-configuration.json)
- [sample/sql_postgre.hpp](/sample/sql_postgre.hpp), [main.cpp](/main.cpp) (`postgres` demo)
- [KI-009](/docs/known_issues.md)

## 11. Implementation Plan
- [ ] `vcpkg.json` feature `pqxx`
- [ ] `CMakeLists.txt`: option above `project()`, manifest feature, `find_package` with pkg-config fallback, link `libpqxx::pqxx`, FetchContent removed
- [ ] `CMakeUserPresets.example.json`; `CMakePresets.json` back to `OFF`
- [ ] Docs (§8), KI-009 closed, new KI

## 12. Verification Plan
- [ ] AC-1: `py -3 .agent/scripts/build.py --preset windows-x64-debug --fresh --test`
- [ ] AC-2, AC-4: Windows user preset with PQXX ON, `--fresh`, run `atugcc_sample postgres`
- [ ] AC-3: Linux user preset with PQXX ON in WSL after `sudo apt install libpqxx-dev pkg-config`
- [ ] AC-5, AC-6, AC-7: `grep`, `lint_docs.py`
- [ ] Every AC row has its evidence in `testrecord.md`

## History / Amendments
- 2026-12-04: drafted (user: configure fails with PQXX ON on Windows).
- 2026-12-04: user: default OFF, commit `CMakeUserPresets.example.json` (Assumptions 6, 8).
- 2026-12-04: approved by the user.
- 2026-12-04: user decision: the Windows link failure found in AC-2 (vcpkg libpqxx is a DLL whose `zview`/`prepped` export `std::string_view` members; LNK2005 against `atugcc_core`) goes to 030-02 as KI-065, 030-02 next. AC-2 narrowed to configure, AC-4 checked on Linux.
