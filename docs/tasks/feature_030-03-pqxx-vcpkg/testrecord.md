# Test record 030-03: libpqxx from vcpkg or system packages

- Spec: [030_03_pqxx_vcpkg.md](/docs/specs/030_03_pqxx_vcpkg.md), plan: [plan.md](plan.md)
- Branch: `feature/030-03-pqxx-vcpkg`

## Runs
| Run | Command | Code | Result | Notes |
|---|---|---|---|---|
| R0 | `cmake --preset windows-x64-debug` with `ATUGCC_ENABLE_PQXX=ON`, before the change | `main` + local ON | configure fails: `Could NOT find PostgreSQL`, `Could NOT find PkgConfig` (`_deps/pqxx-src/cmake/config.cmake:33`) | the user's report |
| R1 | `build.py --preset windows-x64-debug --fresh --test --report` | U1–U4 | exit 0, 77/77, 0 warnings | report `out/test-reports/windows-x64-debug/20261204-135725/`; vcpkg list: 32 packages, none `libpq`, `libpqxx` or `openssl` |
| R2 | `CMakeUserPresets.example.json` copied unchanged to `CMakeUserPresets.json`; `build.py --preset windows-x64-debug-pqxx --fresh` | U1–U4 | configure done (938.7 s; vcpkg built openssl 3.6.3, libpq, libpqxx 8.0.2); `libpqxx_DIR` = the build's `vcpkg_installed/x64-windows/share/libpqxx`; build fails only at linking `atugcc_sample`: LNK2005 ×11 `std::basic_string_view<char>` members, `pqxx.lib(pqxx.dll)` vs `atugcc_core.lib(memory_dump.cpp.obj)` | cause: `zview`, `prepped` are `PQXX_LIBEXPORT` and derive from `std::string_view`. User decision: KI-065, 030-02 |
| R3 | WSL: `apt-get install libpqxx-dev pkg-config` (8.0.2, PGDG), `build.py --preset linux-x64-debug-pqxx --fresh` | U1–U4 | exit 0, 0 warnings | libpqxx 8.0.2 ships no CMake config: `libpqxx_DIR-NOTFOUND`, found through pkg-config (`pkgcfg_lib_libpqxx_pqxx` = system `libpqxx.so`) |
| R4 | WSL: `atugcc_sample`, `atugcc_sample postgres` (R3 build) | U1–U4 | table lists `postgres`; prints `User ID: 1, User Name: test`, exit 0 | server: PostgreSQL 16 in WSL, role `aadm`, DB `atug`, table `userinfo` |
| R5 | WSL: `build.py --preset linux-x64-debug --fresh --test --report` | U1–U4 | 76/77, 0 warnings; `PlaygroundServer` failed `test_span_flood_keeps_memory_flat` (longest pause 1.82 s, limit 0.5 s) | report `out/test-reports/linux-x64-debug/20261204-143624/`; known flaky timing check KI-020, unrelated to this task (PQXX off, no server code changed) |
| R5b | WSL: `build.py --preset linux-x64-debug --label probe` | U1–U4 | 12/12, `PlaygroundServer` passed | KI-020 set OPEN (revisit condition: failure without other host load) |
| R6 | `grep -c 'PostgreSQL/17' CMakeLists.txt`; `grep -n FetchContent CMakeLists.txt`; `grep -c '"ATUGCC_ENABLE_PQXX": "OFF"' CMakePresets.json`; JSON parse of `vcpkg.json`, `CMakeUserPresets.example.json`; drive or home paths in the example | U1–U4 | 0; no match; 1; ok; 0 | |
| R7 | `lint_docs.py` after `archive_docs.py` | U4 | exit 0 | |

## Acceptance criteria
| AC | Evidence | Result |
|---|---|---|
| AC-1 | R1 (Windows); Linux default suite R5, R5b | Pass |
| AC-2 | R2 configure (amended 2026-12-04: link is KI-065) | Pass |
| AC-3 | R3 | Pass |
| AC-4 | moved to 030-02 for Windows (KI-065); Linux R4 | Pass (Linux) |
| AC-5 | R6 | Pass |
| AC-6 | R7, KI-009 CLOSED | Pass |
| AC-7 | R6 | Pass |

## Reviews
| Unit | Reviewer | Question | Findings | Resolution |
|---|---|---|---|---|
| U1–U4 | cpp-reviewer (fresh) | does the change match §2.2; can configure break (option before `project()` and `VCPKG_MANIFEST_FEATURES`, toggling in an existing cache, `ALIAS` of a non-global imported target, example preset names and paths, docs vs code) | none; info: (1) §2.2 says `REQUIRED`, the code uses `QUIET` plus its own `FATAL_ERROR` that names what to install; (2) the Linux guide said "through pkg-config" only | (1) kept: the message is the one §2.2 asks for; (2) guide now says "their CMake config, else pkg-config" |
