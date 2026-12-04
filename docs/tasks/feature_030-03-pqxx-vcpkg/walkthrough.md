# Walkthrough 030-03: libpqxx from vcpkg or system packages

## Result
- `ATUGCC_ENABLE_PQXX=ON` no longer fetches libpqxx with FetchContent and no longer needs a PostgreSQL install path. `CMakeLists.txt` declares the option above `project()` and adds the vcpkg manifest feature `pqxx` ([`vcpkg.json`](/vcpkg.json)), which installs libpqxx with libpq and OpenSSL. Without vcpkg, libpqxx comes from system packages: their CMake config, else pkg-config. `atugcc_sample` links `libpqxx::pqxx`.
- `CMakePresets.json` keeps the option off: no default build or CI run installs libpq. [`CMakeUserPresets.example.json`](/CMakeUserPresets.example.json) has `windows-x64-debug-pqxx` and `linux-x64-debug-pqxx`; copy it to `CMakeUserPresets.json`.
- Windows: configure works (the user's error is gone); linking `atugcc_sample` against the libpqxx DLL fails with LNK2005 (KI-065, 030-02, user decision). Linux: builds and `atugcc_sample postgres` reads the row from the PostgreSQL server in WSL.
- KI-009 CLOSED.

Evidence: [testrecord.md](testrecord.md).

## Follow-ups
- KI-064: connection string with a password in `sample/sql_postgre.hpp` (030-02).
- KI-065: Windows link with the libpqxx DLL (030-02).
- KI-020 back to OPEN: the playground span-flood timing check failed again with no other host load (R5), passed on re-run.
- Next task (user decision 2026-12-04): 030-01 → 030-02.

## Units
All four units `lead (small)`; no `lead (fallback)` units.
