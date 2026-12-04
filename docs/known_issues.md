# Known Issues & Follow-ups

Every follow-up or non-blocking finding gets a `KI-NNN` id here and is referred to by that id from walkthroughs, testrecords and specs.

- **Status**: `OPEN`, `PLANNED` (a task owns it), `DEFERRED` (revisit when the condition in the Owner column happens), `CLOSED` (with the closing task or commit, or `dropped: <reason>`).
- **The status decides the file**: OPEN and PLANNED stay here; DEFERRED lives in [known_issues_deferred.md](/docs/known_issues_deferred.md); CLOSED in [archive/known_issues_closed.md](/docs/archive/known_issues_closed.md), a sealed record. Change the Status cell, then run `py -3 .agent/scripts/archive_docs.py` to move the row and section. Nothing is deleted.
- New entries go at the bottom with the next free id across all three files (the highest id in any of them + 1).
- At boot, `py -3 .agent/scripts/lint_docs.py --boot` shows only this file's table; `--ki KI-NNN` prints one entry from any of the three files.

| ID | Status | Area | Found | Owner |
|---|---|---|---|---|
| KI-001 | PLANNED | docs/cpp_evolution | 090-01 | lesson candidates (070-04); `source_location.md` written by 010-08, `format.md` by 070-03, `concepts.md` by 070-11, `filesystem.md` by 070-12 |
| KI-015 | PLANNED | web playground runner (process tracking) | 070-02 | 070-05 (public use, user decision) |
| KI-020 | OPEN | `PlaygroundServer` span-flood pause under host load | 070-08 | — (revisit condition met 2026-12-04, 030-03) |
| KI-023 | PLANNED | legacy pattern headers (namespaces, non-inline definitions) | 090-05 | 021-01, 022-01, 023-03, 023-05, 024-01 |
| KI-059 | PLANNED | include/atugcc/engine (native handles) | 060-01 | 060-06 |
| KI-060 | OPEN | .agent/scripts/naming_check.py (two names on main) | 060-01 | — |
| KI-061 | OPEN | include/atugcc/core, include/atugcc/pattern (comment-only constraints) | 090-15 | — |
| KI-063 | OPEN | sample/general_structure (does not compile) | 040-03 | — (user: fix it as a demo, or delete it) |
| KI-064 | PLANNED | sample/sql_postgre.hpp (connection string in code) | 030-03 | 030-02 |
| KI-065 | PLANNED | CMakeLists.txt / Windows link with libpqxx (LNK2005) | 030-03 | 030-02 |
| KI-068 | OPEN | .agent/scripts/subagent_run.py (`argon` alias: model gone from agy) | 030-01 | — |

## KI-001 — `docs/cpp_evolution` pages referenced but missing
Specs reference six evolution pages that do not exist: `cmake_modernization.md` (spec 01), `concepts.md` (03), `filesystem_format.md` (05), `source_location.md` (06), `trace_console_toggle.md` (08_001), `tracer_benchmarking.md` (08_002). Spec 04 still marks `chrono_format.md` as "(예정)" although the page exists.
**Next**: write them under Phase 5, or in the task that next touches each module; a new spec lists the page under Documentation Updates.
**Update (090-05)**: Phase 5 is now the [lesson candidate list](/docs/lesson_candidates.md); each page there is written as a lesson (070-03, 070-04) or with the task that next touches the module. `tracer_benchmarking.md` is no longer needed: 020-03 was cancelled (KI-022 keeps what it would have measured).
**Update (010-08)**: [`source_location.md`](/docs/cpp_evolution/source_location.md) is written.
**Update (070-03)**: `filesystem_format.md` is split. The format half is [`format.md`](/docs/cpp_evolution/format.md) (lesson `format_text`); the filesystem half is left to 070-12 (candidate E9). `concepts.md` is left to 070-11 (E1).
**Update (070-11)**: [`concepts.md`](/docs/cpp_evolution/concepts.md) is written (lesson `concepts`).
**Update (070-12)**: [`filesystem.md`](/docs/cpp_evolution/filesystem.md) is written (lesson `filesystem_paths`), the filesystem half of `filesystem_format.md`. Still open: the pages of 070-04 and keeping the existing pages true to the code.

## KI-015 — A lesson can leave a process the playground does not track
`web/server/runner.py` runs every build and lesson in its own session and kills the process group on Stop, on the time limit and after the program exits. A descendant that calls `setsid()` (or double-forks into a new session) leaves that group and survives the run; if it keeps the output pipe open, a reader thread stays blocked (a daemon thread, so the server still exits). Spec 070-02 accepts this: the playground is local and runs the user's own lessons. Found by codex review of 070-02 U3.
Such a descendant also delays the end of a run: after the main process exits, the runner waits up to 2 s per output reader for the pipe to close, so `done` can come later than the 1 s that Stop promises (codex review of 070-06 U4; unchanged by 070-06).
**Next**: a public playground (070-05) needs real isolation (cgroup or container per run), which also bounds memory and CPU.

## KI-020 — `test_span_flood_keeps_memory_flat` failed once under host load
During 070-08 the full `linux-x64-debug` suite ran while the same machine built the frontend (Vite), drove headless Edge and served a second playground. `PlaygroundServer` failed one check: longest pause between span updates 1.01 s (limit 0.5 s). Run alone right after, it passed twice (0.23 s, 0.21 s); 070-06 recorded 0.32 s. 070-08 changed no server code.
**Next**: if it fails again without other load on the host, look at the server's tick under load; otherwise consider measuring the pause in CPU time of the server or relaxing the limit for shared hosts.
**Update (030-03)**: failed again on 2026-12-04 in a full `linux-x64-debug --fresh --test` run (WSL, build tree on `/mnt/c`) with no other build or test on the host: longest pause 1.82 s. Re-run of `--label probe` right after: passed. 030-03 changed only the PQXX build path (off in this preset). The revisit condition is met.

## KI-023 — Legacy pattern headers: global namespaces and non-inline definitions in headers
`factory.hpp`, `decorator.hpp`, `command.hpp`, `iterator_concept.hpp` and `injection.hpp` under `include/atugcc/pattern/` put their code in top-level namespaces (`factory`, `decorator`, …) instead of `atugcc::pattern::*`, and define functions in the header without `inline` (`factorySample()` and the like; `injection.hpp` has three). A program that includes one of them from two translation units fails to link (multiple definition), so a lesson cannot share them with a unit or a second file. None has a test or Tracer calls; only `main.cpp` uses them: since 040-03 each is a demo of the sample console (`atugcc_sample factory`, …), run by the test `sample.all`, and every demo stays in `main.cpp` because of the link failure. On 2026-10-29 the five samples built on `linux-x64-debug` (`-Wall -Wextra -Werror`) and ran to exit 0 (090-05 testrecord R1). 040-03 removed the dead commented calls `astate::stateChangeSample()` and `observer::observerSample()` from `main.cpp`.
**Next**: each pattern task (021-01, 022-01, 023-03, 023-05, 024-01) fixes its own header and keeps its `main.cpp` demo building (or replaces it). Closed with the last of them.
**Includes KI-031 (2026-11-06)**: when `terminal_formatter.hpp` moves, restore the console code pages that `detail::enableWindowsAnsi()` changes (as `lessons/support/console_utf8.cpp` does), or move the console setup out of the library header.

## KI-059 — Engine: how a system exposes native OS and graphics handles
Some engine users need the native handle behind a facade: `HWND` or an X11/Wayland display and window to create a Vulkan surface, or to open an OS dialog. 060-01 left this open (spec Assumption 8): the earlier draft's `std::any` or `void*` is not allowed (Core rules forbid `void*`; `std::any` makes the caller name a platform type, which pulls `<windows.h>` across the public boundary), and public engine headers include only standard and atugcc headers (impl.md §5a, test `EngineHeaders.OnlyStdAndAtugccIncludes`).
**Next**: 060-06 decides it when the RHI backend needs a surface from the window backend; the likely shape is an internal backend-to-backend call in `src/engine/` that never reaches a public header. A public escape hatch for users is a separate decision in that spec.

## KI-060 — `naming_check.py` exits 1 on main
`py -3 .agent/scripts/naming_check.py` reports two names that were already on main before 060-01: `partition_point` (`std::ranges::partition_point`, `include/atugcc/pattern/detail/diagram_parts.hpp:29,33,37`) and `sent_to` (`tests/pattern/test_visualizer.cpp:589-591`). The check is not part of the docs gate, so nothing failed; a task that relies on its exit code would see a failure it did not cause. 060-01 added its own three standard names to `ALLOWED`.
**Next**: add `partition_point` to `ALLOWED`, and rename `sent_to` or allow it after checking what it is; a small maintenance change for the next task that touches the script or those files.
**Also (090-15 review)**: `naming_check.TOKEN_RE` reads a digit separator (`1'000`, used in `include/atugcc/pattern/detail/span_timing.hpp`) as the start of a char literal that runs to the next `'` on the line, and does not know prefixed raw strings (`u8R"(…)"`), so it can miss a name after such a literal. `contract_check.py` has a fixed copy of the pattern (`TOKEN_RE` with `num` and the raw-string prefix); the same fix can move into `naming_check.py`, and `contract_check.py` can then import it again.

## KI-061 — Public headers: constraints kept as comments that a higher level could hold
The mistake-proof rule ([impl.md](/.agent/rules/impl.md) §1a, 090-15) checks only ban phrases. 090-15 searched the headers for constraints worded otherwise and found these, each kept only in a comment:
- [ring_buffer.hpp](/include/atugcc/core/ring_buffer.hpp) `payload` "valid until next write" (a `string_view` into the buffer; level 2 would hand out a copy or a guard);
- `ring_buffer.hpp` "Write (single-thread only)" and "Read (Logger-thread only)" (level 1 would split writer and reader handles);
- [observer.hpp](/include/atugcc/pattern/observer.hpp) `Subject` "use it from one thread";
- [event_stream.hpp](/include/atugcc/pattern/detail/event_stream.hpp) `ScopedSpan` must not outlive its Tracer (an `assert` only, in debug builds);
- [log_registry.hpp](/include/atugcc/core/detail/log_registry.hpp) "Callers must guard writes" (an internal `detail` header; recorded for completeness).

Each change is an API change of that header, so the header's own task decides it (spec 090-15 Assumption 9).
**Next**: when a task touches one of these headers, it raises the constraint to the highest level that holds or tags it `CONTRACT: <why>`; the review checklist item (delegation.md §8) asks for it.

## KI-063 — `sample/general_structure/hardware_interfacing_system.hpp` does not compile
No file included it before 040-03, so it was never built. Included in `main.cpp` for a `hardware` demo, it fails on MSVC: `SystemSyncService` uses `ISystem` before its declaration at line 79 (lines 34, 37, 41), and `MainScheduler` cannot be created because it does not override `ISystem::getState` / `setState` (line 194). It also has `using namespace std;` at file scope (line 16) and discards a `[[nodiscard]]` value (line 70). `recipe_mgr.hpp` next to it was not checked. 040-03 left the demo out (spec History).
**Next**: the user decides: finish the sketch as a `hardware` demo of the sample console, or delete `sample/general_structure/`.

## KI-064 — Connection string with a password in `sample/sql_postgre.hpp`
The `postgres` demo opens `pqxx::connection` with a literal string that holds the database name, user and password. The Core rule says no connection strings in code. 030-03 only changed how libpqxx is found (spec 030-03 Assumption 7).
**Next**: 030-02 (pqxx backend) reads the connection from configuration (environment variable or a git-ignored file) and the demo uses it.

## KI-065 — Windows: a target that links the libpqxx DLL fails with LNK2005
vcpkg builds libpqxx for `x64-windows` as a DLL. `pqxx::zview` and `pqxx::prepped` are `PQXX_LIBEXPORT` classes derived from `std::string_view`, so MSVC exports the base's members from `pqxx.dll`. `atugcc_sample` also links `atugcc_core`, whose objects (first `memory_dump.cpp.obj`) define the same `std::basic_string_view<char>` members: LNK2005, LNK1169. Configure works, every other target builds; Linux (shared `.so`) links and runs.
**Next**: 030-02 (user decision 2026-12-04). Candidates: libpqxx and libpq static on Windows through an overlay triplet only when PQXX is on, or pqxx inside the backend's own library whose interface carries no pqxx or `std` types (both together are possible). Not `/FORCE:MULTIPLE`.

## KI-068 — `argon` alias in `subagent_run.py` names a model agy no longer offers
`gemini-4-argon-high` is not in agy's model list (found 2026-12-04 with `flash`, which was moved to `gemini-4-hydrogen-medium`). The implementer chain step 3 and the reviewer chain step 2 (delegation.md §6) fail with "model is not recognized" until it is changed.
**Next**: the user picks the replacement (agy lists Gemini 4 Neon, Carbon, Hydrogen and Orchestrator (Argon)); update the alias and `test_agent_scripts.py`.
