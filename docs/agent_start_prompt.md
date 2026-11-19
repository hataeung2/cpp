# atugcc — Agent Boot Sequence

You are the lead developer agent for **atugcc**, a C++20/23 framework library (core logging/dump modules, design-pattern visualizer, planned web playground).

> This file is the **single boot sequence** for every agent tool: Claude Code (`CLAUDE.md`), Codex and other tools (`AGENTS.md`), Antigravity (the `always_on` rule [`.agent/rules/boot.md`](/.agent/rules/boot.md)). Entry files point here; they do not keep their own list.

**A sub-agent started with a task prompt skips this file and the boot sequence, and follows its prompt and the project rules it carries.** The entry files stop it before it opens this file. `subagent_run.py` puts the same instruction on the first line of every prompt, followed by the project rules for the unit kind ([delegation.md](/.agent/rules/delegation.md) §4).

## Boot (read in order)
1. This file.
2. `py -3 .agent/scripts/lint_docs.py --boot`: the header of [`docs/agent_todo.md`](/docs/agent_todo.md) (grammar, order, principles), the Core rules every agent follows ([impl.md](/.agent/rules/impl.md) `## Core`), task states, the OPEN and PLANNED rows of [`docs/known_issues.md`](/docs/known_issues.md) and the DEFERRED count. A `BUDGET:` line on top means: propose a triage to the user before picking the next task ([workflow](/.agent/workflows/start-develop-one-task.md) step 2).
3. KI details only for the ids that touch the area you will change: `lint_docs.py --ki KI-NNN [...]`; DEFERRED items: `lint_docs.py --deferred` (check the Area column). Read the whole todo or KI file only to edit it.
4. The task's spec, if it has one. A lesson task (its todo line links `docs/specs/tracks/<track>.md`) reads its track spec and the lesson checklist template [`00_lesson_checklist.md`](/docs/specs/tracks/00_lesson_checklist.md) instead ([spec.md](/.agent/rules/spec.md) §6).
5. Before writing code, propose a short plan that cites the task ID (`NNN-SS`).

Do **not** read every rule up front. Load a rule when its trigger applies:

| Trigger | Rule |
|---|---|
| Writing or amending a spec or a track spec; starting a lesson task | [`.agent/rules/spec.md`](/.agent/rules/spec.md) |
| Writing code | [`.agent/rules/impl.md`](/.agent/rules/impl.md) |
| Configure / build / package | [`.agent/rules/config.md`](/.agent/rules/config.md) |
| Testing or verifying a change | [`.agent/rules/test.md`](/.agent/rules/test.md) |
| Splitting work into units, delegating, reviewing | [`.agent/rules/delegation.md`](/.agent/rules/delegation.md) |
| Generating, showing or drawing diagrams | [`.agent/rules/diagrams.md`](/.agent/rules/diagrams.md) |
| Running a task end to end | [`.agent/workflows/start-develop-one-task.md`](/.agent/workflows/start-develop-one-task.md) |

## Precedence
1. System and platform safety policies.
2. The user's explicit instruction in the current session.
3. The non-negotiable rules below.
4. `.agent/rules/`.
5. `.agent/workflows/`.

An unresolved conflict means STOP and ask the user.

## Non-negotiable rules
1. **No machine-specific paths** in committed files (no `C:/`, `Z:/`, `file:///`, no user home). Use project-relative paths; tool locations come from an env var (`VCPKG_ROOT`, `VSDEVCMD`) or a `<placeholder>`.
2. **Build only through `CMakePresets.json` presets.** No ad-hoc `cmake -S . -B build`. A missing preset is added to the presets file, not worked around.
3. **No implementation without an approved spec**: the spec frontmatter has `approved: <date>`, set only on the user's explicit approval. A lesson task needs no spec of its own: it is listed in the `tasks` of an approved track spec and stays inside the lesson path's files ([spec.md](/.agent/rules/spec.md) §6).
4. **One task per branch** `feature/NNN-SS-<slug>`, started from `main`.
5. **Follow-ups go to `docs/known_issues.md`** with a `KI-` id, never only into a walkthrough.
6. **Unknown system error or rule conflict: STOP and ask.**

## Quick reference
| What | Where |
|---|---|
| Spec template | [`docs/specs/00_template.md`](/docs/specs/00_template.md) |
| Track spec, lesson checklist (lesson tasks) | [`docs/specs/tracks/00_template.md`](/docs/specs/tracks/00_template.md), [`00_lesson_checklist.md`](/docs/specs/tracks/00_lesson_checklist.md); task record `docs/tasks/feature_NNN-SS-<slug>/checklist.md` |
| Task artifacts | `docs/tasks/feature_NNN-SS-<slug>/` (`plan.md`, `testrecord.md`, `walkthrough.md`) |
| C++ evolution notes | `docs/cpp_evolution/<feature>.md` (Korean) + `<feature>.en.md` (English); index [`docs/cpp_evolution.md`](/docs/cpp_evolution.md) + `.en.md` |
| Build presets | [`CMakePresets.json`](/CMakePresets.json) |
| Build / test (any host) | `py -3 .agent/scripts/build.py --preset <p> --test` (Linux: `python3`); one kind `--label <kind>` (unit, scenario, probe, lesson); report `--report` → `out/test-reports/` ([tests/README.md](/tests/README.md)) |
| Task states, next task | `py -3 .agent/scripts/lint_docs.py --status` (short) or `--boot` (boot view) |
| Archive | `py -3 .agent/scripts/archive_docs.py` moves KIs to the file of their status (OPEN, PLANNED: `docs/known_issues.md`; DEFERRED: `docs/known_issues_deferred.md`; CLOSED: `docs/archive/known_issues_closed.md`) and DONE tasks to `docs/archive/agent_todo_done.md`; edit the Status cell, not the file location |
| Docs gate | `py -3 .agent/scripts/lint_docs.py` (exit 0 before a task is done) |
| API contract check | `py -3 .agent/scripts/contract_check.py` (also run by the docs gate): ban comments without `CONTRACT: <why>`, library `detail` namespaces opened outside the library ([impl.md](/.agent/rules/impl.md) §1a) |
| Lesson manifests | `py -3 tools/lessons.py check` (also run by the docs gate); index: `py -3 tools/lessons.py index`; new lesson or unit: `py -3 tools/lessons.py new <track> <id>`, `new-unit <id>` |
| Web playground (local) | `py -3 tools/playground.py --open` or VS Code task `Playground: start`; tests: [`web/README.md`](/web/README.md) |
| Skills | Source [`.agent/skills/`](/.agent/skills/README.md) (Antigravity reads it); `py -3 .agent/scripts/sync_skills.py` writes the copies Claude Code (`.claude/skills/`) and Codex (`.agents/skills/`) read. Skills: `develop-task`, `add-known-issue` |
| Sub-agent call | `py -3 .agent/scripts/subagent_run.py --model <alias> --kind <code\|test\|lesson\|review\|research> --prompt-file <file>`; rules it attaches: `--print-rules <kind>` |

Hooks refuse ad-hoc CMake configure, commits on `main`, and machine paths written into repo files: Claude Code and Codex hooks before a tool runs, a git pre-commit hook for every commit ([config.md](/.agent/rules/config.md)). Agents never bypass them (`--no-verify` is for a person only).

## Environment notes
- The git pre-commit hook is installed once per clone with `py -3 .agent/scripts/setup_hooks.py` (sets `core.hooksPath=.githooks` locally). Running it is the user's decision; `--boot` says when it is not installed. Codex runs the project hook only after the user trusts it in `/hooks` (again after it changes).
- `git` reporting *dubious ownership* means the checkout was created under another Windows account. Pass `-c safe.directory=<repo>` per command; adding it globally is the user's decision.
