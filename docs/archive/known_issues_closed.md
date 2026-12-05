# Closed Known Issues

Closed known issues. `py -3 .agent/scripts/archive_docs.py` moves a KI here when its Status becomes CLOSED, from docs/known_issues.md or docs/known_issues_deferred.md. A sealed record: do not edit entries.

| ID | Status | Area | Found | Owner |
|---|---|---|---|---|
| KI-002 | CLOSED | legacy spec links | 090-01 | dropped: sealed records, the docs lint reports them as INFO by design (2026-11-06, 090-08 triage) |
| KI-003 | CLOSED | git / main | 090-01 | closed 2026-10-28 (fast-forward, user decision) |
| KI-004 | CLOSED | CMakePresets.json | 090-01 | closed by 090-01 Step 5 |
| KI-005 | CLOSED | pattern visualizer (all diagram backends) | 090-01 | closed by 020-04 |
| KI-007 | CLOSED | Windows build / Boost | 090-01 | closed by 090-03 |
| KI-008 | CLOSED | `.claude/hooks/guard.py` | 090-01 | closed by 090-06 |
| KI-009 | CLOSED | CMakeLists.txt (PQXX option) | 090-01 | 030-03 |
| KI-011 | CLOSED | lesson and example output on Windows consoles | 020-04 | closed by 090-06 |
| KI-012 | CLOSED | `.agent/scripts/build.py` (`--gtest-filter` on TSan) | 020-05 | closed by 090-06 |
| KI-013 | CLOSED | `core::Logger` (source location) | 070-01 | closed by 010-08 |
| KI-014 | CLOSED | `core::Logger` (thread safety) | 070-01 | closed by 010-08 (shared-safe contract) |
| KI-017 | CLOSED | `tools/playground.py` (`--port` with `--dev`) | 070-02 | closed by 070-02-01 |
| KI-019 | CLOSED | links in `lessons/**/*.md` unchecked | 070-08 | closed by 090-04 |
| KI-021 | CLOSED | `core::Logger` / `MemoryDump` (dump target per instance) | 090-05 | closed by 010-08 |
| KI-024 | CLOSED | no CI | 090-05 | 090-14 |
| KI-025 | CLOSED | `RingBuffer::flushToQueue` / `LogQueue` (many producers, no consumer) | 010-08 (review) | closed by 010-08 (auto-flush off; consumer: 010-09) |
| KI-026 | CLOSED | Linux crash signal handler (async-signal-safety) | 010-08 (review) | closed by 010-09 |
| KI-027 | CLOSED | `<Windows.h>` reaches every user of `logger.hpp` | 010-08 | closed by 010-09 |
| KI-030 | CLOSED | `Logger` order across a thread handoff (`CrashDump` normal flaky under load) | 010-10 (gate) | closed by 010-09-01 |
| KI-031 | CLOSED | `enableWindowsAnsi()` (console code pages not restored) | 090-06 (spec) | merged into KI-023 2026-11-06 (090-08 triage) |
| KI-035 | CLOSED | C++20 modules (Windows only; Linux GCC 13) | 2026-11-03 check | closed by 070-13 |
| KI-040 | CLOSED | `tools/playground.py` (WSL localhost forwarding stopped) | user, 2026-11-04 | closed by 070-02-02 |
| KI-043 | CLOSED | `scripts/parse_dump.py` (old dump parser, a third script folder) | 090-07 | closed 2026-11-05 (deleted, user request) |
| KI-044 | CLOSED | `libs/` (only `CMakeLists.txt`; sources in `src/libs/`, headers in `include/atugcc/libs/`) | 090-07 | closed by 040-01 |
| KI-045 | CLOSED | `atugcc_sample` `--prepare-dump --dump-now` (Linux `DUMP-V1` file no tool reads) | KI-043 check | closed 2026-11-05 (`writeDumpNow`, user request) |
| KI-047 | CLOSED | `subagent_run.py` (no sub-agent preamble added by the runner) | 090-08 | closed by 090-12 |
| KI-050 | CLOSED | lessons on Windows Debug (`abort()` dialog) | 070-17 | 070-25 |
| KI-051 | CLOSED | web/frontend theme.css (Exercises panel always visible) | 070-07 | fixed: `ol.exercises` selector + `test/panelCss.test.ts` |
| KI-052 | CLOSED | web frontend tests (`npm --prefix web/frontend test` from the repo root) | 070-16-01 | 070-25 |
| KI-053 | CLOSED | lesson `device_state_machine` (120 ms wait, README exercise 1) | 070-20 | 070-25 |
| KI-064 | CLOSED | sample/sql_postgre.hpp (connection string in code) | 030-03 | 030-02 |
| KI-065 | CLOSED | CMakeLists.txt / Windows link with libpqxx (LNK2005) | 030-03 | 030-02 |
| KI-068 | CLOSED | .agent/scripts/subagent_run.py (`argon` alias: model gone from agy) | 030-01 | closed 2026-12-04: aliases renamed to `<family>-<light\|heavy>`, `gemini-heavy` = `gemini-4-neon-medium` (user decision) |

## KI-002 — Stale links in legacy specs
Specs 03, 04 and 05 link `/include/atugcc/core/ring_buffer.h`, the header's name at the time; it is now `ring_buffer.hpp`. Legacy specs are records of their round and are not edited (spec.md §5). The docs lint reports these as information, not errors.
**Closed (2026-11-06, 090-08 triage, user decision)**: dropped. Nothing to do: legacy specs stay as they are and the lint already reports their links as INFO.

## KI-003 — `main` is behind the integrated work
`main` is 8 commits behind `feature/dedicated-console`. Every feature branch is already merged linearly into that tip, so `main` can be fast-forwarded. Until then, new branches cannot follow the "branch from `main`" rule; 090-01 branched from `feature/dedicated-console` (spec 090-01 Assumption 7).
**Closed** 2026-10-28: the user approved the merge; `main` was fast-forwarded to the end of 090-01 (local; not pushed).

## KI-004 — Machine-specific paths in `CMakePresets.json`
`windows-base` hard-coded the vcpkg toolchain path and the Visual Studio Ninja path of one machine, which broke Non-negotiable Rule 1 and other machines' builds; `.agent/rules/CMakePresets.example.json` repeated them. The README's `ctest --preset windows-x64-debug` failed because no `testPresets` existed.
**Closed** (090-01 Step 5): presets hold no machine paths; the toolchain is chosen in `CMakeLists.txt` (`-DCMAKE_TOOLCHAIN_FILE`, `ATUGCC_VCPKG_ROOT`, `VCPKG_ROOT`, else system packages); Ninja comes from the VS developer environment; `testPresets` added; the example file was removed. Remaining Windows dependency: KI-007.

## KI-005 — Diagram formatters drop repeated messages
The sequence output of all three backends (`mermaid_formatter.hpp`, `plantuml_formatter.hpp`, `d2_formatter.hpp`) skips any `(from, to, action)` already seen, so a repeated call (e.g., an Observer broadcasting twice) is drawn once and its order is lost. The state output does the opposite and draws duplicate edges. No output bounds the diagram's width, so wide traces shrink to unreadable text in a web view. (The class-tree output drops duplicate relations too; that is correct for structure and stays, spec 020-04 Assumption 3.)
**Closed** by 020-04: sequences keep every message in order and merge only consecutive repeats (`label ×N`); identical state edges merge into one with a count; long traces split into budgeted parts (`diagramParts`). Output is byte-identical to before for traces within every budget, without repeats, with labels not longer than `labelWrap` and (Mermaid) without `;` in labels (golden test `AC7_OutputUnchangedFromBeforeSplitting`); longer labels are now wrapped, Mermaid `;` is escaped, and a state machine over `maxStates` gets an `over budget` note.

## KI-007 — Windows build has no Boost on this machine
`windows-x64-debug` configures MSVC 19.51 but stops at `find_package(Boost)`: no standalone vcpkg exists on this machine, and the VS developer environment points `VCPKG_ROOT` at Visual Studio's bundled vcpkg, which supports manifest mode only and has no Boost. This is most likely why the README once said the env var "was not recognized" on Windows. Linux presets (debug, asan, tsan) build and pass in WSL with the system Boost 1.83.
**Options** (user decision): (a) add a `vcpkg.json` manifest with `boost-lockfree` (+ a `builtin-baseline`) so the bundled vcpkg installs it per build directory; (b) install a standalone vcpkg with Boost and set `ATUGCC_VCPKG_ROOT`; (c) keep Boost a system prerequisite and document it.
**Closed** by 090-03 (option a, user decision 2026-10-28), with a git registry in `vcpkg-configuration.json` instead of `builtin-baseline` (the bundled vcpkg has no built-in ports): `vcpkg.json` + `vcpkg-configuration.json` (baseline = release 2026.07.29). `windows-x64-debug` now configures with the bundled vcpkg and no env var set, builds warning-free under `/W4 /WX`, and passes the suite.

## KI-008 — Command hook matches text inside quoted strings
`guard.py` checks the whole command line, so a command that only *mentions* an ad-hoc configure (a heredoc writing test data, a `grep` for the pattern) is refused. Seen once in 090-01 while adding the hook's own tests.
**Workaround**: put such text in a file and run the file. A fix would strip quoted strings and heredoc bodies before matching.
**Closed** by 090-06, differently from the fix above (stripping text would let `bash -c "…"` through and keep unquoted false positives such as `grep -B 3`): `.agent/scripts/shell_commands.py` splits the command into the simple commands that would run (Bash and PowerShell rules) and the guard judges only the program position; shell strings, substitutions and text fed to a shell are judged inside; a command it cannot split falls back to the old regex. Before: 7 of 13 sample commands wrongly refused, 1 missed; the commit-on-main check had the same flaw (spec 090-06 AC-1–AC-4).

## KI-009 — PostgreSQL include path in `CMakeLists.txt`
With `ATUGCC_ENABLE_PQXX=ON` on Windows, `CMakeLists.txt` sets `PostgreSQL_INCLUDE_DIR` to one machine's install directory. The option is off by default, so no preset is affected.
**Next**: 030-02 (pqxx adapter) moves it to a cache variable or `find_package(PostgreSQL)`.
**Closed** (030-03): libpqxx with its libpq comes from the vcpkg manifest feature `pqxx` or from system packages (`find_package(libpqxx)`, else pkg-config); the path and the FetchContent of libpqxx are gone. Windows configure with `ATUGCC_ENABLE_PQXX=ON` works.

## KI-011 — `×` may print garbled on non-UTF-8 Windows consoles
Counts use the UTF-8 sign `×` (`C3 97`). `atugcc_pattern_example` does not switch the Windows console to UTF-8, so a cp949 console can show mojibake. Library output (strings) is correct UTF-8.
**Next**: set the console output code page in the example (next to the existing ANSI setup), or document `chcp 65001`.
Span output (020-06) has the same problem: the live line starts with `⏱` (U+23F1, `E2 8F B1`), and durations in the live line and the `formatTimings()` table use `µs` (U+00B5, `C2 B5`). Spec 020-06 §2.5 leaves a `[t]` fallback option to this item.
**Closed** by 090-06, with a corrected premise: the example already switches the console to UTF-8 (`enableWindowsAnsi()`, since `f37bd35`); the lesson executables did not, and they print Korean, `×`, `µs` and `⏱`. Every `lesson_<id>` now links `lessons/support/console_utf8.cpp`, which switches a console stdout to UTF-8 and restores the previous output code page at normal exit (`#pragma init_seg(lib)`, so later static destructors still print UTF-8). No `[t]` fallback. Test: `LessonConsoleCodePage` (hidden cp949 console, spec 090-06 AC-8, AC-9). Not restoring in the example: KI-031; raw ANSI colours in a plain console host: KI-032.

## KI-012 — `build.py --gtest-filter` fails silently on the TSan preset
`build.py --preset linux-x64-tsan --target atugcc_tests --gtest-filter <f>` runs the test binary directly. GCC 13's ThreadSanitizer aborts under the ASLR entropy of WSL2 / Ubuntu 24.04 kernels, so the run exits 66 with no output. `ctest` is not affected: `tests/CMakeLists.txt` adds a `setarch <arch> -R` launcher for TSan builds, and `--test` goes through ctest.
**Workaround**: `setarch $(uname -m) -R out/build/linux-x64-tsan/bin/atugcc_tests --gtest_filter=<f>` in WSL, or `--test`.
**Next**: `build.py` prefixes the same launcher when the preset's `ATUGCC_SANITIZERS` contains `thread`.
**Closed** by 090-06, differently from the plan above: `--gtest-filter <f>` now runs `ctest --preset <p> -R ^AllTests$ --verbose` with `GTEST_FILTER=<f>`, so the launcher and the `TSAN_OPTIONS` suppressions (which the direct run also missed) come from the CMake test properties, on every preset that builds `atugcc_tests`. Before: exit 66, no output; after: `setarch "x86_64" "-R"` in the test command, `Running 1 test`, exit 0; a failing filtered test exits non-zero (spec 090-06 AC-5).

## KI-013 — `Logger::log(Level, ...)` records its own location, not the caller's
The overloads `log(fmt, args...)` and `log(Level, fmt, args...)` in `include/atugcc/core/logger.hpp` call `std::source_location::current()` inside their own body, so every line they write shows `logger.hpp:41` instead of the caller. Seen in the 070-01 lesson output. Only the overload that takes a `source_location` first reports the caller.
**Next**: take `std::source_location loc = std::source_location::current()` as a defaulted parameter (a format-string wrapper struct that captures the location is the usual way with a variadic `std::format_string`).
**Closed** by 010-08: `FormatWithLocation`, a `consteval` wrapper that takes the format string and the caller's `source_location`; call sites unchanged; `LoggerTest.RecordsCallerLocation` passes on MSVC and GCC.

## KI-014 — One `Logger` must not be used by two threads at once
`Logger::log` locks its mutex only around `history_`; `m_buffer.write(...)` (a `RingBuffer`, documented single-thread only) and the live-output write run outside it. Two threads logging through one `Logger` race on the ring buffer. ThreadSanitizer did not report it in 070-01 because the following `std::cout` write happened to order the threads. Found by codex review of 070-01 U4b; the lesson `thread_and_log` now gives each worker its own `Logger` and explains why.
**Next**: decide whether `Logger` is meant to be shared (then hold the lock across the ring-buffer write, or use a per-thread buffer) and state the contract in the header.
**Closed** by 010-08 (user decision 2026-10-30: one Logger may be shared): the Logger's own ring buffer is gone, the history is under the mutex, crash-dump lines go to the calling thread's `DbgBuf`, live output goes through `std::osyncstream`. TSan tests `SharedAcrossThreads` and `LiveOutputLinesDoNotInterleave` (mutants killed). The measured cost of sharing is in the 010-08 testrecord; per-thread buffers inside the shared Logger are 010-09.

## KI-017 — `--port` does not move the page in `--dev` mode
`tools/playground.py --port N` sets the first port the API server tries. Without `--dev` the API server also serves the page, so `--port` is the page port. With `--dev` the page comes from the Vite dev server, which is fixed at 5173 (`DEV_PORT`, `strictPort` in `web/frontend/vite.config.ts`), so `--dev --port 9000` moves only the API server and the page stays on 5173. The user read `--port` as the page port. Found by the user after 070-02.
**Next**: make `--port` the page port in both modes: in `--dev`, pass it to Vite (and to the API server's `--allow-origin` list) and let the API server pick any free port, since the page reaches it through the Vite proxy. Update the `--help` text, `web/README.md` and the VS Code tasks to match.
**Closed** by 070-02-01: `--port` is the page port in both modes; with `--dev` the API server takes any free port.

## KI-019 — Links in `lessons/` Markdown are not checked
`lint_docs.py` checks links only in top-level files and under `docs/`, `.agent/`, `.claude/` (`DOC_DIRS`). Links in `lessons/intro.md` and the lesson and unit READMEs are checked by nothing, so renaming a lesson folder (070-03, 070-04) breaks them silently. 070-08 checked the intro's 7 links once with a scratch script (testrecord R3). The page resolves links the same way as `lint_docs.py` (relative, or `/` from the repository root).
**Next**: add `"lessons"` to `DOC_DIRS` in `.agent/scripts/lint_docs.py` and fix whatever it reports; that also covers every lesson README.
**Closed** by 090-04: `lessons/` is in `DOC_DIRS`; the 8 Markdown files there had no broken link.

## KI-021 — Every `Logger` registers the crash handler and creates an empty dump file, whatever its config
`Logger` holds an `alog::MemoryDump` member ([logger.hpp](/include/atugcc/core/logger.hpp), `m_dump`). The `MemoryDump` constructor ([memory_dump.hpp](/include/atugcc/core/memory_dump.hpp)) registers the process-wide crash handler (`sigaction(SIGSEGV)` / `SetUnhandledExceptionFilter`) and opens `log/crash_dump_<time>.log` under the current directory. So every `Logger`:
- creates that file even with `Config::enableCrashDump = false`, and always in `log/`: `Config::dumpDir` is used only by `dump()`;
- overwrites the static `dump_fd_` (`dump_handle_` on Windows) without closing the previous one (`~MemoryDump` is defaulted): one descriptor leaks per extra `Logger`, and a crash writes only into the newest file;
- registers the handler again.
Seen 2026-10-29: 0-byte files in `lessons/tracks/02_patterns/01_device_state_machine/log/` (six, one per run, although the lesson sets `enableCrashDump = false`) and `lessons/tracks/01_essentials/02_thread_and_log/log/` (three in the same millisecond: the lesson creates three `Logger`s because of KI-014). `.gitignore` hides `log/`, so nothing reported it.
**Next**: 010-08: prepare the dump target only when `enableCrashDump` is set, in `dumpDir`, once per process (or close the previous one), and decide which component owns the process-wide handler.
**Closed** by 010-08: `MemoryDump::ensurePrepared(dir)` registers the handler and opens the file once per process; `Logger` calls it only with `enableCrashDump`; explicit prepares close the previous descriptor; an empty auto-prepared file is removed at normal exit (CTest `DumpPrepare_*`).

## KI-024 — No CI: every check runs on one machine
The repository has no `.github/` workflow. Builds, tests and the docs gate run only locally (`build.py`, `lint_docs.py`), and at the 090-05 check the local `main` was 7 commits ahead of `origin/main`. A regression on another compiler or OS, or a skipped gate, shows only when someone runs it by hand.
**Next**: user decision: push, and add a CI workflow (Linux Clang 20 presets and the docs gate first; Windows MSVC needs a runner with Visual Studio). It publishes to an outside service, so it is not done without that decision.
**Closed (090-14)**: [`.github/workflows/ci.yml`](/.github/workflows/ci.yml) runs the docs gate and the full `linux-x64-debug` suite on every push to `main` and `feature/**` ([config.md](/.agent/rules/config.md) §6). MSVC, the sanitizer presets and the web tests are KI-055, KI-056 and KI-057.

## KI-025 — Every thread pushes into a single-producer queue that nobody drains
`RingBuffer::write` calls `flushToQueue()` once the buffer is more than half full (128 of 256 blocks by default), and `flushToQueue()` pushes into `globalLogQueue()`, a `boost::lockfree::spsc_queue` (`log_queue.hpp` (`include/atugcc/core/log_queue.hpp`, removed by 010-09)): one producer thread only. Each thread's `DbgBuf` buffer is a producer, and so is each `Logger`'s own `m_buffer`, so two threads that log enough push at the same time: a data race (undefined behaviour) even when every thread has its own `Logger`, so the KI-014 workaround does not avoid it. No code outside `tests/core/test_ring_buffer.cpp` consumes the queue, so after 4096 blocks every flush fails and only `drop_count_` grows. Each `Logger::log` line is also stored three times (`history_`, `m_buffer`, the thread's `DbgBuf`), and `history_` at capacity shifts the whole vector under the mutex for every new line (`erase(begin)`). Found while weighing the KI-014 contract for 010-08 (2026-10-30); not yet reproduced under TSan.
**Next**: 010-08: one producer per queue (a queue per thread drained by one consumer, or a multi-producer queue), a consumer that owns output, one copy per line.
**Closed** by 010-08: `RingBuffer` no longer flushes by default (`kNoAutoFlush`), so no thread pushes into the queue implicitly and the crash buffer keeps the newest blocks; the Logger's duplicate ring buffer and the vector shift are gone. Explicit `flushToQueue()` is documented as single-producer. A consumer thread is 010-09.

## KI-026 — The Linux crash signal handler calls functions that are not async-signal-safe
`signalHandler` in [memory_dump.hpp](/include/atugcc/core/memory_dump.hpp) formats its messages and the dump header with `std::snprintf`, which POSIX does not list as async-signal-safe, and reads the executable path through a `const std::string&` (`getExePath()`); it does write only with `::write` to the descriptor prepared before the crash. A crash inside `malloc` or inside stdio can therefore deadlock or corrupt the dump. Found by codex review of 010-08 U2 (2026-10-30); 010-08 does not change the handler.
**Next**: 010-09, which reworks the crash dump to cover every thread's buffer: format the numbers with a small signal-safe integer-to-text helper and keep the executable path in a fixed `char` buffer filled at preparation time.
**Closed** by 010-09: the handlers (`src/core/crash_handler_posix.cpp`, `crash_handler_win.cpp`) and the DUMP-V2 writer (`src/core/memory_dump.cpp`) use only `write`/`WriteFile`, `sigaction`, `raise`, atomics and a hand-written decimal formatter; the executable path is a fixed `char[4096]`; every `struct sigaction` the handler restores is built at install time (codex review of 010-09 U5a, U5b).

## KI-027 — `logger.hpp` brings `<Windows.h>` (and its `min` / `max` macros) into every user
`include/atugcc/core/logger.hpp` includes `memory_dump.hpp`, which includes `<Windows.h>` on Windows. Every file that uses `Logger` therefore gets the Win32 macros, and `std::min(a, b)` / `std::max(a, b)` stop compiling there (`error C2589`). Seen in 010-08: `tests/core/logger_contention_probe.cpp` failed on `windows-x64-debug` once a `NOMINMAX` that U2 had added to the public header was removed again (defining it in a public header changes the macros for code that wants them). The probe now writes `(std::min)(...)`. This predates 010-08: `Logger` included `memory_dump.hpp` before too, and it is the kind of exposure [impl.md](/.agent/rules/impl.md) §5 forbids for third-party headers.
**Next**: 010-09: `logger.hpp` needs only `MemoryDump::ensurePrepared` and `dump`; declare what it needs in a small header and keep `memory_dump.hpp` (and `<Windows.h>`) to `src/` and the files that install handlers.
**Closed** by 010-09: `memory_dump.hpp` declares only and includes standard headers; platform code moved to `src/core/`; `logger.hpp` no longer includes `memory_dump.hpp`. `tests/core/crash_probe.cpp` includes only `logger.hpp` and calls `std::min` unparenthesised (AC-10, builds on `windows-x64-debug`). Code that used Win32 APIs through these headers now includes `<Windows.h>` itself (`tests/core/dump_prepare_probe.cpp`); `adefine.hpp` includes `memory_dump.hpp` for its `REGISTER_MEMORY_DUMP_HANDLER` macro.

## KI-030 — Lines of a thread that just ended can be delivered after lines of the thread that started after it
Seen 2026-10-30 during the 010-10 gate: `CrashDump` mode `normal` (010-09 AC-2 check) failed twice in the full Windows suite with `P6: ... in order False` (no line missing or duplicated). Reproduced on `main` (`c4caa62`, before any 010-10 code): 2 of 8 runs of `check_crash_dump.py --modes normal` on `windows-x64-debug` while other builds loaded the machine; it passes on an idle machine. In that mode producers 4–7 stop half-way and a new thread, started after `join()`, logs the rest of the same producer's lines, so the check expects the two threads' lines in order.
Likely cause (not confirmed by a test): `drainLocked` (010-09 plan D3, sustained load) skips the 1 ms holdback for a buffer that is at least half full. The new thread's busy buffer is delivered at once while the last records of the ended thread, in a buffer below half, are still held back, so they reach the sinks in a later batch. Per-thread order (`threadSeq`) is never broken; the 010-09 contract does not promise order between threads, but a `join()` orders them, and users will expect the log to follow it.
**Next**: 010-09-01 (user decision 2026-10-30: fix). Planned fix: when any buffer is taken without holdback, take every record older than the newest record taken from it from all buffers too (or apply the holdback limit per batch instead of per buffer), plus a probe mode that repeats the handoff under load.
**Closed** by 010-09-01: the cause was confirmed first (`crash_probe handoff`, 64-slot buffers, 500 rounds: 497–500 rounds out of order on both hosts before the fix). `drainLocked` now reads, before collecting, the time of the last published record of every buffer it takes without holdback and takes records from all buffers only up to the largest of these times (or the 1 ms limit, whichever is later). `logger.hpp` states the order contract: a line whose `log()` happens before another's is delivered first, except two calls on different threads that read the same clock tick.

## KI-031 — `enableWindowsAnsi()` changes the console code pages and never restores them
`detail::enableWindowsAnsi()` (`include/atugcc/pattern/detail/terminal_formatter.hpp`, called by `atugcc_pattern_example`) calls `SetConsoleOutputCP(CP_UTF8)` and `SetConsoleCP(CP_UTF8)`. Code pages belong to the console, not the process, so the user's cmd window stays at 65001 (output and input) after the example exits. Found while drafting 090-06, which adds a restoring setup for lessons only (spec 090-06 Assumptions 11, 14).
**Next**: when KI-023 moves the legacy pattern headers, restore the previous code pages on exit (as `lessons/support/console_utf8.cpp` does) or move the console setup out of the library header.
**Closed (2026-11-06, 090-08 triage, user decision)**: merged into KI-023, which now carries the code page restore.

## KI-035 — C++20 modules build only on Windows; the Linux build never compiles them
Checked 2026-11-03. `CMakeLists.txt` turns on `CMAKE_CXX_SCAN_FOR_MODULES` and adds the `FILE_SET CXX_MODULES` (`src/core/alog.cppm`, `modules/sample_module.cppm`) only on Windows, and `main.cpp` guards `import sample_module;` with `_WIN32`. On `windows-x64-debug` (MSVC, VS 18) both interfaces recompile to `.ifc` and `atugcc_sample` links with no warning, but nothing calls into a module (the `sample_module::name()` call in `main.cpp` is commented out) and no test covers one. The base preset sets `CMAKE_CXX_SCAN_FOR_MODULES` to `OFF`; the plain `set(... ON)` in `CMakeLists.txt` hides it on Windows. On Linux (WSL Ubuntu 24.04, GCC 13.3, CMake 3.28.3) a direct `g++ -std=c++20 -fmodules-ts` build of `sample_module.cppm` and an importer compiles and links, but the program crashes (SIGSEGV); CMake's module scanning needs GCC 14 or later. clang is not installed.
**Next**: 070-13 (after 070-11 and 070-12, user decision 2026-11-03): pick the Linux toolchain (GCC 14+ or clang; also KI-033), enable modules on both hosts through the presets, add a test that runs module code, and decide which toolchain features (`import std`, …) the lesson covers.
**Closed** by 070-13: the Linux presets build with Clang 20 (libstdc++ 14) and CMake 4, module scanning is on in every preset, `modules/atugcc/core.cppm` (module `atugcc.core`) replaces `alog.cppm` and `sample_module.cppm`, and `tests/modules/` runs module code on both hosts. `import std` is KI-036; the modules lesson is 070-14.

## KI-040 — The playground starts although Windows cannot reach the WSL server
On Windows the API server runs in WSL on `127.0.0.1`, and the browser and Vite reach it through WSL2's localhost forwarding (NAT mode, done by `wslrelay.exe`). On 2026-11-04 `wslrelay.exe` was not running: `tools/playground.py --dev --port 9000` printed its addresses as usual, and the Vite proxy logged `ECONNREFUSED` for every `/api` request. A server on a fixed port (8799) in WSL was not reachable either. `wsl --shutdown` and a new start bring the forwarding back. Found by the user.
**Next**: after the server reports its address, check from Windows that `/api/health` answers; if not, stop with the fix in the error message.
**Closed** by 070-02-02: on Windows `playground.py` waits up to 10 s for `/api/health` and otherwise stops with `error: Windows cannot reach the API server in WSL ...` and `wsl --shutdown`, before Vite starts.

## KI-043 — `scripts/parse_dump.py` may be obsolete
The repository has three script folders: `scripts/` (only `parse_dump.py`), `tools/` (user tools) and `.agent/scripts/` (agent tools). `parse_dump.py` was written by 010-07 for the fixed 128-byte block dump of that time; since 010-09 and 010-10 the crash dump and the log map are read by `tools/read_dump.py`. Found by the 090-07 structure review; not checked against a current dump.
**Next**: run `parse_dump.py` on a current crash dump. If `tools/read_dump.py` covers everything it shows, delete it and the empty `scripts/` folder (and the mentions in legacy records stay as history); otherwise move it to `tools/`.
**Closed** 2026-11-05 (user request, no task): `parse_dump.py` is deleted with the `scripts/` folder. Checked on two current files: a DUMP-V2 crash dump from `crash_probe abort` (Windows) stops it at `Could not find header/body separator`, while `tools/read_dump.py` prints the header fields and all 2061 records; the Linux `atugcc_sample --prepare-dump <f> --dump-now` file is cut into 128-byte blocks although it holds an `ATGLBUF1` thread buffer, so the levels and lengths it prints are wrong (`level=1 len=5185` for the buffer header). That second file is KI-045.

## KI-044 — `libs/` holds only a CMake file
`libs/CMakeLists.txt` builds `shape` (static) and `sound` (shared) from `src/libs/*.cpp` with headers in `include/atugcc/libs/`, so the folder named after the libraries contains neither their sources nor their headers. Found by the 090-07 structure review.
**Next**: 040-01 (shape / sound modernization) decides the layout, e.g. `libs/<name>/{include,src}` or the `CMakeLists.txt` moved next to the sources.
**Update** 2026-11-05 (user decision, no task): `libs/` stays as the home of general-purpose libraries for the framework; the candidates and the layering (`core` → `libs` → `engine`) are in [lib_candidates.md](/docs/lib_candidates.md). `shape` and `sound` are samples of a static and a shared library build, not libraries, so 040-01 now moves them under `sample/` (out of `include/atugcc/libs/` and `src/libs/`) instead of modernizing them, and gives `libs/` the per-library layout `libs/<name>/{CMakeLists.txt, include/atugcc/<name>/, src/, tests/}`. 040-01 closes this entry.
**Closed** by 040-01: `shape` and `sound` are in `sample/libs/` (built only with `ATUGCC_BUILD_SAMPLES`, in `namespace sample`); `include/atugcc/libs/` and `src/libs/` are gone; `libs/CMakeLists.txt` holds only the layout comment until the first library adds `add_subdirectory(<name>)`.

## KI-045 — The sample app's Linux dump flags write a file no tool reads
On Linux, `atugcc_sample --prepare-dump <file> --dump-now` (`main.cpp`) writes a `DUMP-V1` header and `--BINARY-BLOCKS--` and then the calling thread's raw `ATGLBUF1` buffer (`DbgBuf::dumpToFd`). `tools/read_dump.py` reads only DUMP-V2 dumps and ATGLMAP1 log maps and refuses it (exit 2); the old `parse_dump.py` read it as 128-byte blocks and printed wrong fields (KI-043). On Windows the same flags write the thread's text through `MemoryDump::dump()` into `log/dump<time>.log`, which is plain text. Found by the KI-043 check.
**Next**: when `main.cpp`'s dump flags are next touched, make the Linux path write a DUMP-V2 dump (the Logger's crash dump writer) so `read_dump.py` reads it, or drop the `DUMP-V1` header and the flags.
**Closed** 2026-11-05 (user request, no task): `--dump-now` calls `MemoryDump::writeDumpNow("manual", 0)` whenever a target is prepared (the `--prepare-dump` file, or the one `MemoryDump` prepares under `log/` by itself), so both hosts write a DUMP-V2 dump of every thread's buffer; the text dump through `MemoryDump::dump()` is left only for when no target could be prepared. Checked on `windows-x64-debug` and `linux-x64-debug`, with and without `--prepare-dump`: `tools/read_dump.py` exits 0 and prints all 255 records (4 arguments, 125 + 125 + 1 thread lines). The writer itself is covered by `test_posix_dump.cpp` and `test_dump_handle.cpp`; the sample's flags have no test.

## KI-047 — The runner does not tell a sub-agent to skip the boot sequence
Sub-agents run in the repo root, where `AGENTS.md` (codex) and the Antigravity rules point to the boot sequence. Since 090-08 the lead writes "You are a sub-agent ... do not run the repository's boot sequence" as the first line of every prompt ([delegation.md](/.agent/rules/delegation.md) §4). `subagent_run.py` could add that line itself, but it must stay identical to the ai_sec copy (its docstring).
**Next**: when the runner moves into a shared kit, add the line in the runner and drop it from the prompt rule.
**Closed** by 090-12 (user decision 2026-11-06: done now, other repositories are not considered): `subagent_run.py` puts `SUBAGENT_PREAMBLE` on the first line of every prompt (once, also when the prompt file already starts with it), `CLAUDE.md`, `AGENTS.md` and `.agent/rules/boot.md` stop a sub-agent on their first line, and the lead no longer writes the line ([delegation.md](/.agent/rules/delegation.md) §0, §4).

## KI-050 — Windows Debug lessons: an `abort()` dialog blocks unattended runs
In a `windows-x64-debug` lesson build, an uncaught exception calls `std::terminate` → `abort()`, and the Debug CRT shows a modal "Debug Error! abort() has been called" dialog. The program does not end until someone clicks it (then exit code 3). `py -3 tools/exercises.py check` and any other unattended run reach their time limit instead: the exercise `error_expected` `remove_catch` (`exit = "nonzero"`) is reported as "not finished" on `windows-x64-debug`, while the web (Clang, `SIGABRT`) passes it at once (070-17 testrecord). A person running the lesson locally sees the dialog and can click it.
**Next**: user decision. Candidate: `lessons/support/console_utf8.cpp` (linked into every lesson as `atugcc_lesson_console`) also sends CRT reports to stderr on Windows (`_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT)`, `_CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE)` + `_CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR)`), so an abort prints a line and exits 3 as in Release; it changes every lesson's crash behaviour on Windows, so it is not part of 070-17.
**Closed (070-25)**: `lessons/support/crt_report.cpp` (linked into every lesson through `atugcc_lesson_console`) sends `_CRT_ERROR` and `_CRT_ASSERT` reports to stderr and switches off `_CALL_REPORTFAULT` in Windows Debug builds when no debugger is attached. An uncaught exception now prints `abort() has been called` and ends with exit code 3 at once; `remove_catch` passes on `windows-x64-debug` and `thread_and_log` `remove_join` became an automatic exercise.

## KI-051 — The Exercises panel is always shown above the active panel
`web/frontend/src/theme.css` has `.exercises { display: flex; … }` (070-17, about line 364). The panel `#panel-exercises` has the classes `panel exercises`, so this later rule overrides `.panel { display: none }` and the Exercises panel (about 312 px) stays visible above whichever tab is active (Diagrams, Output, Events…). The active panel starts lower down and, with a lot of content, the right column scrolls more than it should. Seen in the browser check of 070-07 (the replay bar sat below an empty block); the replay itself works.
**Next**: scope the list styles to a child element (or `.exercises.active`) so `.panel`'s `display: none` wins when the tab is not active; check every tab in the browser. A one-line CSS fix, left out of 070-07 because it changes another task's panel.
**Closed** (2026-11-12): the list rule is now `ol.exercises` (the panel div keeps the `exercises` class but no longer matches it); `web/frontend/test/panelCss.test.ts` fails when a bare class of a panel div sets `display`. Checked in the browser: every tab shows only its own panel, and the Exercises list looks the same. Side effect: the Exercises panel now has the standard panel padding like the other tabs.

## KI-052 — `npm --prefix web/frontend test` fails from the repository root
The command documented in `web/README.md` (Verification table) and in the spec verification plans, run from the repository root on Windows (Node with the installed `vitest` 5.0.5), fails every test file with `Vitest failed to find the current suite` (`TypeError: Cannot read properties of undefined (reading 'config')`). The same tests pass (13 files, 164 tests) when run as `cd web/frontend && npm test`. Found while verifying 070-16-01; no frontend file changed in that task. It matters because the documented command gives a false red (or, if skipped, no frontend check at all).
**Next**: find the cause (candidate: vitest resolving config or a second instance from the repository root's working directory when `--prefix` is used) and either fix it or change the documented command to `npm --prefix web/frontend run test` / `cd web/frontend && npm test` after confirming which form works on both hosts.
**Closed (070-25)**: the cause is the drive letter's case, not `--prefix`: with a working directory whose drive letter is lower case (as this session's VS Code shell started), both forms fail every file, with an upper-case letter both pass (reproduced with cmd `cd /d` in either case). Vitest is loaded once under each spelling of the path. `npm test` now starts Vitest through `web/frontend/scripts/vitest.mjs`, which moves to the upper-case spelling first; setting `root` or `process.chdir` in `vite.config.ts` did not help (the CLI has already loaded Vitest by then). The documented command is unchanged.

## KI-053 — `device_state_machine`: the worker may not reach `tick == 4` in the 120 ms `main` waits
The worker ticks every 25 ms and `main` stops it after `sleep_for(std::chrono::milliseconds(120))`. Timer precision (about 15.6 ms on Windows) lets only 3–5 ticks run, so README exercise 1 ("after RUN, for example at `tick == 4`, transition to `AbortState` or `EmergencyState`") may show no new transition. Found while solving the exercise for 070-20 (both compilers): with the wait raised to 250 ms the trace and the diagram show `RUN -> EMERGENCY` and the log line says `final state: EMERGENCY`. The 070-20 exercise text tells the reader to raise the wait.
**Next**: the lesson's own task (070-04 / 021–024 rewrite of this lesson): wait for the last tick (a count or a `stop_token` signal) instead of a fixed time, or raise the wait, and say so in the README exercise.
**Closed (070-25)**: `main` waits on a `std::latch` that the worker counts down after tick `kTicks` (6) instead of `sleep_for(120 ms)`; 20 runs in a row reached all ticks, and the README exercise no longer asks to raise a wait.

## KI-064 — Connection string with a password in `sample/sql_postgre.hpp`
The `postgres` demo opens `pqxx::connection` with a literal string that holds the database name, user and password. The Core rule says no connection strings in code. 030-03 only changed how libpqxx is found (spec 030-03 Assumption 7).
**Next**: 030-02 (pqxx backend) reads the connection from configuration (environment variable or a git-ignored file) and the demo uses it.
**Closed** (030-02): `sample/sql_postgre.hpp` is deleted; the `postgres` demo in `main.cpp` uses `atugcc::backend::Database` and reads the connection from `ATUGCC_DB_CONNECTION` (password in `PGPASSWORD` or `~/.pgpass`); the tests read `ATUGCC_TEST_PG_CONNECTION`.

## KI-065 — Windows: a target that links the libpqxx DLL fails with LNK2005
vcpkg builds libpqxx for `x64-windows` as a DLL. `pqxx::zview` and `pqxx::prepped` are `PQXX_LIBEXPORT` classes derived from `std::string_view`, so MSVC exports the base's members from `pqxx.dll`. `atugcc_sample` also links `atugcc_core`, whose objects (first `memory_dump.cpp.obj`) define the same `std::basic_string_view<char>` members: LNK2005, LNK1169. Configure works, every other target builds; Linux (shared `.so`) links and runs.
**Next**: 030-02 (user decision 2026-12-04). Candidates: libpqxx and libpq static on Windows through an overlay triplet only when PQXX is on, or pqxx inside the backend's own library whose interface carries no pqxx or `std` types (both together are possible). Not `/FORCE:MULTIPLE`.
**Closed** (030-02): with the `postgres` database backend selected, the overlay triplet `cmake/triplets/x64-windows.cmake` links libpqxx and libpq statically; `atugcc_sample` links on Windows. The triplet makes vcpkg build every port from source once, which needed the `vcpkg-boost` fix for CMake 4.3+ (vcpkg baseline raised to `0455f51aaf`).

## KI-068 — `argon` alias in `subagent_run.py` names a model agy no longer offers
`gemini-4-argon-high` is not in agy's model list (found 2026-12-04 with `flash`, which was moved to `gemini-4-hydrogen-medium`). The implementer chain step 3 and the reviewer chain step 2 (delegation.md §6) fail with "model is not recognized" until it is changed.
**Resolution** (2026-12-04, user decision): aliases name family and weight instead of model codenames, so a model update changes only the id: `gemini-light` (was `flash`), `gemini-heavy` (was `argon`, now `gemini-4-neon-medium`), `claude-light` (`sonnet`), `claude-heavy` (`opus`, now `claude-opus-5-5-medium`), `gpt-light` (`terra`), `gpt-heavy` (`luna`). Runner, tests, delegation.md and the task workflow updated.
