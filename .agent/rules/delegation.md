---
trigger: model_decision
description: When splitting a task into units, delegating code or investigation to a sub-agent, or asking for a review
---

# Sub-Agent Delegation & Cross-Review Rules (atugcc)

**Principle: the author of a change never verifies it alone.** Every delivered change (code, test, doc) is checked once by an agent that did not write it, and every unit passes a mechanical check (build, test, grep) run by the lead.

Sub-agents write drafts and review; the lead does everything else (§7). Machine checks (both compilers, sanitizers, the full suite) are the strongest verifier in C++; model review covers what they cannot see (spec conformance, design, missing cases).

## 0. Roles
- **Lead**: the agent the user started this session with: Claude Code, Codex or Antigravity. It designs, splits the work into units, runs every check, moves task states and commits (§7).
- **Sub-agent**: an agent the lead starts with a task prompt, through `subagent_run.py` or the lead tool's own sub-agent feature. It skips the boot sequence and follows its prompt and the project rules that come with it (§4).
- **Fresh reviewer**: a read-only sub-agent with a new context. It may share the lead's model family, so it reviews **ordinary** units and is the last fallback for risky ones (§8).
- **Other-family reviewer**: a reviewer whose model family is not the lead's, for risky units the lead wrote itself.

What differs per lead tool is this table only. To use these rules in another project or with another lead, change this table and the aliases in `subagent_run.py`.

| Lead tool | Lead family | Call sub-agents | Sub-agent line and project rules | Fresh reviewer | Other-family reviewer |
|---|---|---|---|---|---|
| Claude Code | Claude | `subagent_run.py` (agy, codex); Agent tool (`Explore`, `cpp-reviewer`) | the runner adds both (`--kind`); `CLAUDE.md` stops Agent-tool sub-agents, `cpp-reviewer` gets the rules with `--print-rules review` | `cpp-reviewer` (Agent tool) | codex `gpt-heavy`, then agy `gemini-heavy` |
| Codex | GPT | `subagent_run.py` (agy, codex) | the runner adds both (`--kind`); `AGENTS.md` | codex `gpt-heavy --read-only` | agy `gemini-heavy` |
| Antigravity | Gemini | `subagent_run.py` (agy, codex) | the runner adds both (`--kind`); `.agent/rules/boot.md` | agy `claude-light --read-only` | codex `gpt-heavy` |

The Codex and Antigravity rows are a design (090-12): check them the first time that tool leads a task.

## 1. Who writes and who reviews

| Unit | Author | First-pass reviewer | Final check |
|---|---|---|---|
| **Ordinary** code, test or tool | agy `gemini-light`, ordinary chain §6.1 | fresh reviewer (§0) | lead's per-unit check |
| **Ordinary** doc (spec, KI, walkthrough, testrecord, lesson text) | lead | fresh reviewer or agy `gemini-light` | lead's per-unit check |
| **Risky** (§3) | agy, implementer chain §6.1 | reviewer chain §6.2 (different model family from the author) | lead's per-unit check |

- Mark each unit `Risky: yes/no` in the plan's unit table **before** the first call.
- **Ordinary code goes to agy** (user decision 2026-10-30): it saves the lead's quota and context, and the fresh reviewer is then cross-family to the author: §0 picks every fresh reviewer from a family other than agy `gemini-light`'s (Gemini). Docs stay with the lead because they need the whole task's context and the docs gate rules.
- **Small change**: the lead writes an ordinary unit itself when it is about one function, or when the prompt would be longer than the code (an agy call costs about 45k input tokens, §2). Author in the unit table: `lead (small)`.
- A risky unit the lead had to write itself (`lead (fallback)`) is reviewed by the other-family reviewer (§0).
- No runner sub-agent available: the lead writes and its fresh reviewer reviews when the lead tool runs it itself (§0, column Call sub-agents); otherwise only the lead's machine checks remain. Record "no cross-family review" in `testrecord.md` and tell the user.
- **Mechanical change fixed by the approved spec** (a rename map, a constant, a moved block): the lead may apply it with a deterministic script that has its own tests, instead of an agy call. Author in the unit table: `lead (scripted)`. A risky one still gets the first-pass review from a different family (§6.2) on the resulting diff, plus every machine check (§3 of test.md). First used in 090-02 (41 renames across 12 files: one script run instead of many file-limited agy calls).

## 2. Investigation (reading)
- Understanding the cause or structure needs **3 or more files**, or a whole module: ask a read-only sub-agent first (an in-tool one from §0, such as Claude Code's `Explore`, or agy `gemini-light --read-only`). The lead fills in only what the answer leaves out.
- **Do not delegate one- or two-function lookups.** An agy call costs about 45k input tokens even for a one-line question (measured 2026-10-28: 46,807 input tokens to count three functions in one header).
- Separate facts from judgment: sub-agents return facts (quotes, call sites, condition lists); the lead draws the conclusion.

## 3. Risky units (C++)
A unit is risky if it touches any of:
- atomics, `memory_order`, locks, condition variables, thread lifetime (`std::jthread`, stop tokens);
- object lifetime and ownership: views that can dangle (`std::string_view`, `std::span`, iterators, references stored in members), `shared_ptr` cycles, moved-from use;
- a public header in `include/atugcc/` whose API or ABI changes;
- header-only `inline` definitions, static locals, templates instantiated in several TUs (ODR);
- platform branches (`#ifdef _WIN32`, Win32 / POSIX calls);
- casts and memory layout (`reinterpret_cast`, `std::bit_cast`, alignment, packed structs);
- signal or crash handlers (async-signal-safety, `memory_dump`);
- two or three files that must change together.

## 4. How to call a sub-agent
- agy / codex: `py -3 .agent/scripts/subagent_run.py --model <alias> --kind <kind> --prompt-file <file> [--read-only] [--effort <level>] [--resume <id>] [--files <path> ...]` (Linux: `python3`).
  - `--kind` (required) is the unit kind: `code`, `test`, `lesson`, `review` or `research`. The runner attaches the project rules for it (below); `--print-rules <kind>` prints them without calling a model.
  - The prompt file lives in the lead's scratch directory, outside the repo. Absolute paths appear only in run-time arguments, never in committed files.
  - `--read-only` for research and review; codex always runs read-only (the script refuses otherwise).
  - `--resume <id>` sends review findings or a rejection back to the same implementer conversation.
- **What the runner attaches** (090-12-01; the lead writes none of it): the sub-agent line first (`SUBAGENT_PREAMBLE`), then `## Project rules (<kind>)`: [impl.md](/.agent/rules/impl.md) `## Core`, the limits below, and per kind `test` → [test.md](/.agent/rules/test.md) §2, `lesson` → [lessons/README.md](/lessons/README.md) "레슨 작성 안내", `review` → §8 Review checklist. Then the `--files` list, then the lead's text. The map is `RULE_SECTIONS` in `subagent_run.py`; the docs gate checks every section exists and its size.
- In-tool sub-agents: §0, column Call sub-agents. They start in the repo root, where the entry file (§0, column Sub-agent line and project rules) stops a sub-agent before the boot sequence. An in-tool fresh reviewer gets its rules with `--print-rules review` (§8).

### Sub-agent limits
- "Not found / cannot confirm" is a valid answer. Do not invent an answer to fill a gap.
- Edit files directly. Do **not** create helper scripts for bulk replacement.
- Do not run `git commit`, `checkout`, `switch`, `stash`, `push`, `reset` or create branches. Do not create files in the repo root. Change only the files the prompt names.
- A read-only call (review, research) changes no file.

### The lead's prompt
- **The prompt carries the design, not the finished code**: file, location, signature, behaviour, constraints, the spec section and AC ids it implements. Code written out in a prompt makes the lead the author.

## 5. Keep units and calls small
- **One unit = one file × one concrete change × one deliverable** (code, test or doc, never mixed). Two or three files only when they cannot pass a check apart (a signature and its only caller).
- **`--files` ≤ 3 per call.** Needing more means the unit is wrong.
- Ask questions answerable with **yes/no or a concrete value**. Open questions invite silent omissions.
- **Order**: code units, then test units for code already checked, then doc units.
- Write the item checklist before the call and tick it against the answer.
- **An empty response is not proof of failure**: check `git status` and `git diff --stat` first, then re-delegate only what is left.
- **Verify with `grep -c`**: count the identifiers that must exist after the change. A report saying "done" is not evidence.

## 6. Model chains
### 6.1 Implementer
Risky units:
1. `gemini-light`.
2. `gemini-light` again with `--resume`, carrying the rejection reason or review findings.
3. `gemini-heavy` in a new conversation.
4. The lead (`lead (fallback)`), noted in the unit table and `walkthrough.md`.

Ordinary code, test and tool units: steps 1, 2 and 4 (no `gemini-heavy`; the lead finishes a unit cheaper than another model starts it).

**Fix rounds take the cheaper path** (user decision 2026-10-30): before step 2, compare the cost. A `--resume` round costs about as much as the first call (010-10: 115k input tokens and 7 minutes for a two-line fix; 190k–450k for test-unit rounds). When the findings are small and fixed by the review itself (a line or a function: an errno saved first, an empty catch, a bounds check, a missing assertion), the lead applies them, risky units included, records `review fixes lead (small)` in the unit table, and the reviewer of that unit checks the lead's diff once (§6.3). Step 2 is for findings that need the author's design work (a new mode, a reworked algorithm, many places in one file).

Exit code 3 (quota or rate limit) moves to the next model at once; other failures retry once with a smaller unit.

### 6.2 First-pass reviewer
1. codex `gpt-heavy` (`--effort high` for concurrency, lifetime and UB units; `medium` otherwise).
2. agy `gemini-heavy`.
3. The fresh reviewer (§0).

Skip a step whose model family is the author's.

The question is narrow: "does the change in `<file>` match spec §N / AC-n? List each mismatch with file:line, or answer `none`." codex runs `git diff -- <file>` itself; agy gets the diff in the prompt file. Call with `--kind review`: the reviewer gets the §8 checklist. Findings go back to the implementer as its next attempt (§6.1).
Before each call, tell the user the alias and the reason in one line.

### 6.3 One round only
If the reviewer disagrees, the author reworks once and gets one more review. Still disagreeing: ask the user. Agents do not ping-pong.

## 7. Never delegated
State changes in `agent_todo.md`, spec approval handling, unit splitting and per-unit checks, the Tester verdict, integration, gate runs (build, tests, lint), commits and merges.

## 8. Fresh reviewer
A new context, read-only, checks a diff against the spec and the Review checklist below, answers only the question asked. It may share the lead's model family, so it is the reviewer for **ordinary** units and the last fallback for risky ones; risky units go to a different family first (§6.2). Which agent it is: §0.
- Claude Code: `cpp-reviewer`, defined in [`.claude/agents/cpp-reviewer.md`](/.claude/agents/cpp-reviewer.md), called with the Agent tool and `subagent_type: cpp-reviewer`. It reads the checklist with `subagent_run.py --print-rules review`.
  Agent definitions load when a Claude Code session starts: a session that creates or edits the file uses agy `gemini-light` instead until it restarts.

### Review checklist
Every reviewer (`--kind review`, `cpp-reviewer`) checks the change against the spec section and AC ids named in the request, against the Core rules, and against these risks where the change touches them:
- data races, wrong `memory_order`, lock held across a callback or I/O, deadlock order;
- dangling `std::string_view` / `std::span` / iterators / stored references, use after move, `shared_ptr` cycles;
- public header API or ABI change not listed in the spec;
- ODR: non-`inline` definitions in headers, static locals in header-only code;
- platform branches that compile on only one of MSVC / Clang;
- C++20 modules: a public name missing from a module's export list, an `#include` after an `import` in one source, a macro expected through `import`;
- `reinterpret_cast`, alignment, signed overflow, other undefined behaviour;
- async-signal-safety in signal or crash handlers;
- a test that mirrors the implementation or cannot fail;
- a constraint kept at a lower level than possible ([impl.md](/.agent/rules/impl.md) §1a), or a `CONTRACT:` reason that does not hold.

Answer only the question asked, in this form:
```
VERDICT: none | mismatches
- <file>:<line> — <what is wrong> — <spec §/AC, Core rule or risk item>
NOT CHECKED: <anything you could not confirm, or "nothing">
```
Keep it to the findings. No summary of what the code does.

## 9. Recording
- `plan.md` unit table:

  | Unit | File | Change (what, where, AC) | Check | Risky | Author | Reviewer | Tokens (in / out) | Status |
  |---|---|---|---|---|---|---|---|---|
  | U1 | `include/atugcc/pattern/visualizer.hpp` | add `setBudget()` to `Tracer` (AC-2) | `grep -c "setBudget"` = 2; build `atugcc_tests`; `--gtest_filter=Tracer*` | yes | agy gemini-light | codex gpt-heavy: none | 46k / 1k | done |

- `testrecord.md` has a **Reviews** section: unit, reviewer, question, findings, resolution.
- Model aliases appear only here and in `subagent_run.py`. An alias is `<family>-<light|heavy>` (`gemini-light`, `gpt-heavy`): the family is what §0 and §6.2 check, the weight is the cost tier. A model update changes only the model id in `subagent_run.py`, never an alias (user decision 2026-12-04, KI-068).
