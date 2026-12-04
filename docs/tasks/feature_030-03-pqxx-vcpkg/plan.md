# Plan 030-03: libpqxx from vcpkg or system packages

Spec: [/docs/specs/030_03_pqxx_vcpkg.md](/docs/specs/030_03_pqxx_vcpkg.md) (approved 2026-12-04). Branch `feature/030-03-pqxx-vcpkg`.

## Files
- [MODIFY] `vcpkg.json`: feature `pqxx` (`libpqxx`).
- [MODIFY] `CMakeLists.txt`: `ATUGCC_ENABLE_PQXX` option above `project()` and `VCPKG_MANIFEST_FEATURES`; PQXX block `find_package(libpqxx CONFIG)` with pkg-config fallback, `libpqxx::pqxx`; FetchContent and the Windows include path removed; `atugcc_sample` links `libpqxx::pqxx`.
- [NEW] `CMakeUserPresets.example.json`: `windows-x64-debug-pqxx`, `linux-x64-debug-pqxx`.
- [MODIFY] `CMakePresets.json`: `ATUGCC_ENABLE_PQXX` back to `OFF` (the working tree had `ON`; `main` already has `OFF`, so the committed diff is empty).
- [MODIFY] `README.md`, `docs/guides/linux_build_setup.md`, `docs/known_issues.md` (KI-009 CLOSED, KI-064 new).

No C++ source changes; no `docs/cpp_evolution` page (build only, spec §3).

## Units

| Unit | File | Change (what, where, AC) | Check | Risky | Author | Reviewer | Tokens (in / out) | Status |
|---|---|---|---|---|---|---|---|---|
| U1 | `vcpkg.json` | feature `pqxx` with `libpqxx` (spec §2.2, AC-1, AC-2) | JSON parses; `grep -c libpqxx` = 1 | no | lead (small) | cpp-reviewer: none | — | done |
| U2 | `CMakeLists.txt` | option above `project()`, manifest feature, `find_package` + pkg-config fallback, link `libpqxx::pqxx`, FetchContent removed (spec §2.2, AC-1..AC-5) | AC-5 greps; configure OFF and ON on Windows | no | lead (small) | cpp-reviewer: none | — | done |
| U3 | `CMakeUserPresets.example.json` | two presets, no paths (Assumption 8, AC-2, AC-3, AC-7) | JSON parses; copied file configures | no | lead (small) | cpp-reviewer: none | — | done |
| U4 | docs (README, linux guide, KI-009, KI-064) | spec §8 | `lint_docs.py` exit 0 | no | lead | cpp-reviewer: guide wording (fixed) | — | done |

The units are a few lines each: a sub-agent prompt would be longer than the change (delegation.md §1 "small change"). One fresh-reviewer call covers U1–U4.
