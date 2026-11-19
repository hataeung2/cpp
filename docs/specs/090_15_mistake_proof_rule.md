---
id: 090-15
title: 실수 방지 원칙 — Core 규칙, CONTRACT 검사기, 리뷰 항목
depends_on: [010-11]
unblocks: [060-01-01]
approved: 2026-11-19
---

# Spec 090-15: 실수 방지 원칙 — Core 규칙, CONTRACT 검사기, 리뷰 항목

## 0. Assumptions (please review)
배경: 사용자 결정(2026-11-19) "사람은 항상 실수한다. 원칙을 Core 규칙으로 해서 프로젝트 전체를 이 방식으로 개발한다." 도구(`PassKey`, `ScopeExit`, 컴파일 실패 검사)는 [010-11](/docs/specs/010_11_mistake_proof_tools.md)이 만든다.

| # | Decision | Rejected alternative | Why |
|---|---|---|---|
| 1 | **원칙(단계 4개)**: 공개 API의 제약은 높은 단계부터 고른다. (1) 타입으로 불가능하게: 컴파일 오류(`PassKey`, `enum class`, 소유 타입, concept, 삭제된 함수). (2) 동작을 정의해 안전하게: 사본으로 넘김, `ScopeExit`으로 되돌림. (3) 오류 값으로 알림: `Expected`. (4) 앞의 셋이 불가능할 때만 주석, 반드시 `CONTRACT:` 태그와 그 이유 | 단계 없이 "가능하면 강제" | 단계가 있어야 리뷰가 "이것을 더 높은 단계로 할 수 있었나"를 묻는다. 단계 4에 이유를 요구하면 쉬운 주석으로 끝내는 일이 비싸진다 |
| 2 | **Core에는 한 줄, 자세한 것은 impl.md 새 절 §1a.** Core 줄: `- Constraints on an API: make misuse not compile, else make it safe, else return an error; a comment-only ban needs "CONTRACT: <why>" (§1a).` | Core에 단계와 도구를 모두 | Core 절은 모든 sub-agent 프롬프트에 붙는다(`subagent_run.py`). 한 줄이면 모든 작성자가 원칙을 보고, 자세한 것은 코드를 쓸 때 §1a를 읽는다(Core의 "Read more when you touch" 줄에 `API constraints → §1a`를 더함) |
| 3 | **Core 크기 한도를 1536 → 1792 바이트로 올린다**(`lint_docs.py` `CORE_LIMIT`). 지금 1488 바이트라 새 줄(약 150 바이트)이 들어가지 않는다 | 기존 Core 줄을 줄여 자리를 만듦 | 기존 줄은 모두 sub-agent가 실제로 어긴 적이 있는 규칙이다(090-12-01). 원칙 한 줄을 위해 다른 규칙을 흐리게 하지 않는다. 늘어나는 것은 프롬프트당 약 250 바이트다. 한도를 바꾸는 것은 090-12-01의 결정을 고치는 일이므로 이 스펙의 승인이 곧 사용자 결정이다 |
| 4 | **`CONTRACT:` 태그 형식**: 금지를 적은 주석 줄 또는 그 바로 윗줄에 `CONTRACT: <단계 1–3이 안 되는 이유>`. 예: `// CONTRACT: a signal handler cannot be detected portably, so this cannot be a type or an error.` | 별도 문서 목록 | 이유가 제약 바로 옆에 있어야 읽는 사람이 한 곳에서 이해한다(사용자 선호 "한 곳에서 읽히는 쪽") |
| 5 | **검사기 `.agent/scripts/contract_check.py`**, 문서 gate(`lint_docs.py`)가 부른다(`tools/lessons.py check`와 같은 방식, ERROR). 검사 두 가지: (a) `include/`, `modules/`의 C++ 주석에서 금지 문구(영어: `must not`, `must never`, `do not call`, `don't call`, `never call`, `must only`, `only call`; 한국어: `하지 마`, `부르지 마`, `금지`, 대소문자 무시) 옆에 `CONTRACT:`가 없으면 오류. (b) 라이브러리 밖(`lessons/`, `sample/`, `tests/`, `main.cpp`)에서 `namespace atugcc…::detail`을 여는 코드가 있으면 오류(passkey friend 이름 위조, 010-11 Assumption 6). 테스트는 `test_agent_scripts.py` | (a) clang-tidy 사용자 검사; (b) git hook에서만; (c) 문구 없이 리뷰에만 맡김 | (a) 두 플랫폼 모두에 clang-tidy 플러그인 빌드가 필요하다. 문구 검사는 텍스트로 충분하다. (b) gate는 모든 작업의 끝에서 반드시 돈다. (c) 리뷰는 놓친다(원칙 자신과 같은 이유) |
| 6 | **문구 검사는 바닥만 막는다.** "이 제약을 더 높은 단계로 할 수 있었나"는 기계가 판단할 수 없다. 리뷰 체크리스트([delegation.md](/.agent/rules/delegation.md) §8)에 항목 하나: "a constraint kept at a lower level than possible (§1a), or a `CONTRACT:` reason that does not hold" | 검사기만 | 우선순위는 라이브러리(도구, 010-11)가 정하고, 검사기가 바닥을 막고, 리뷰가 순서를 지킨다 |
| 7 | **기대치를 적는다**: §1a 끝에 "이 원칙은 실수를 막는다. 같은 프로세스의 악의(`reinterpret_cast`, 명시적 인스턴스화 우회)는 막지 못하며, 그것은 프로세스 경계가 맡는다(070-05 공개 플레이그라운드, L11 plugin)" | 없음 | passkey를 보안 장치로 오해하지 않게 한다 |
| 8 | **지금 걸리는 곳 두 곳을 이 작업에서 고친다**: [logger.hpp:59](/include/atugcc/core/logger.hpp)의 "signal handler에서 `log()`를 부르지 마라"는 정당한 단계 4(signal 문맥을 이식성 있게 알 수 없음) → `CONTRACT:` 태그. [engine/error.hpp:4](/include/atugcc/engine/error.hpp)의 "core must not know engine concepts"는 API 제약이 아니라 설계 설명 → 문장을 바꿔 쓴다("core knows no engine concepts") | 검사기에 예외 목록 | 예외 목록은 자라고 잊힌다. 두 곳뿐이다 |
| 9 | **기존 헤더의 제약을 더 높은 단계로 올리는 일은 범위 밖**: 문구 검사에 걸리지 않는 제약(문서 주석의 "valid until", "call X before Y" 같은 것)이 core·pattern 헤더에 있을 수 있다. 이 작업은 찾기만 하고 KI 하나로 남긴다 | 이 작업에서 모두 고침 | 각각이 API 변경이라 그 헤더의 작업이 해야 한다 |
| 10 | **시나리오 테스트 없음**: 공정 작업이다(Phase 9) | — | — |

## 1. Objective
"사람은 실수한다"를 프로젝트 전체의 개발 원칙으로 만든다. 공개 API의 제약은 컴파일러 → 정의된 동작 → 오류 값 → 근거 있는 주석 순으로 고르고, 이유 없는 주석 금지는 문서 gate가 막고, 순서는 리뷰가 본다.

## 2. Requirement Details

### 2.1 Rules
- [impl.md](/.agent/rules/impl.md) `## Core`: Assumption 2의 줄, "Read more" 줄에 `API constraints → §1a`.
- impl.md 새 절 `## 1a. Mistake-proof API (spec 090-15)`: 단계 4개와 각 단계의 도구(010-11), `CONTRACT:` 형식, 검사기가 보는 것, 기대치(Assumption 7), 예: `Recorder::add`(060-01-01, 단계 1), 리스너 교체(단계 2), `NotOnMainThread`(단계 3), `logger.hpp`(단계 4).
- [delegation.md](/.agent/rules/delegation.md) §8 Review checklist: Assumption 6의 항목.

### 2.2 Tooling
- `.agent/scripts/contract_check.py`: `check(root) -> list[Finding]`, CLI(exit 1 when any). 주석 안의 문구만 본다(문자열 리터럴 제외, `naming_check.py`의 토큰 방식 재사용).
- `lint_docs.py`: `contract_check.check`를 불러 ERROR로 보고. `CORE_LIMIT = 1792`.
- `test_agent_scripts.py`: 금지 문구 + 태그 없음 → 오류, 같은 줄·윗줄 태그 → 통과, 문자열 리터럴 안의 문구 → 통과, 한국어 문구, `tests/`의 `namespace atugcc::core::detail` → 오류, `include/`의 `detail` → 통과.

### 2.3 Code
- `include/atugcc/core/logger.hpp:59` 태그, `include/atugcc/engine/error.hpp:4` 문장.

## 3. C++ Standard Evolution
N/A (공정 규칙). 도구의 C++ 진화는 010-11 §3.

## 4. Edge Cases
- [x] False positive: 문자열 리터럴 안의 문구는 보지 않는다. 설계 설명 문장은 바꿔 쓴다(Assumption 8).
- [x] False negative: 문구 목록 밖의 표현은 리뷰가 맡는다(Assumption 6).
- [x] Thread safety / RAII / Platform / Template / ODR / UB: N/A(스크립트와 문서).

## 5. Acceptance Criteria
| ID | Criterion | Verified by |
|---|---|---|
| AC-1 | `contract_check.py`가 §2.2의 경우를 모두 바르게 판정한다 | `test_agent_scripts.py`의 새 테스트 |
| AC-2 | 문서 gate가 태그 없는 금지 문구와 라이브러리 밖 `detail` 정의를 ERROR로 보고한다 | 변이: 임시로 헤더에 태그 없는 문구 / 레슨에 `namespace atugcc::core::detail` → `lint_docs.py` exit 1, 되돌리면 0 |
| AC-3 | 저장소 지금 상태에서 `contract_check.py` exit 0 | 실행 |
| AC-4 | Core 절에 원칙 한 줄, 크기 ≤ 1792 바이트, 모든 kind의 규칙 묶음 ≤ 8192 바이트 | `lint_docs.py` exit 0, `subagent_run.py --print-rules code`·`review` |
| AC-5 | impl.md §1a에 단계 4개, 도구, 태그 형식, 기대치; delegation.md §8에 항목 | 문서 리뷰 |
| AC-6 | 두 preset 전체 테스트 통과(헤더 주석 변경 뒤) | `build.py --preset … --test --report` 두 preset |

## 6. Out of Scope
- 도구 — 010-11
- 기존 헤더의 제약을 높은 단계로 — 새 KI(Assumption 9)
- 원칙을 레슨으로 — `docs/lesson_candidates.md`에 후보 한 줄(이 작업에서 더함)

## 7. Dependencies & Backends
없음.

## 8. Documentation Updates
| Document | Section | Change |
|---|---|---|
| [impl.md](/.agent/rules/impl.md) | Core, 새 §1a | §2.1 |
| [delegation.md](/.agent/rules/delegation.md) | §8 | 리뷰 항목 |
| [agent_start_prompt.md](/docs/agent_start_prompt.md) | Quick reference | `contract_check.py` 한 줄 |
| [lesson_candidates.md](/docs/lesson_candidates.md) | 후보 표 | "실수 방지 API" 레슨 후보 |
| [known_issues.md](/docs/known_issues.md) | 새 KI | Assumption 9 |

## 9. Technical Constraints
- Python 3.11+ (`py -3`, Linux `python3`)

## 10. Context & References
- [naming_check.py](/.agent/scripts/naming_check.py) — 토큰 방식, 같은 모양의 검사기
- [lint_docs.py](/.agent/scripts/lint_docs.py) — `CORE_LIMIT`, `tools/lessons.py check` 부르는 방식
- [090-12-01 spec](/docs/specs/090_12_01_subagent_rules.md) — Core 한도를 정한 곳

## 11. Implementation Plan
- [ ] Step 1: `contract_check.py`와 테스트.
- [ ] Step 2: `lint_docs.py`에 연결, `CORE_LIMIT`.
- [ ] Step 3: 두 헤더 주석.
- [ ] Step 4: 문서(§8).

## 12. Verification Plan
- [ ] `py -3 .agent/scripts/test_agent_scripts.py`
- [ ] AC-2 변이
- [ ] 두 preset 전체 테스트(`--report`)
- [ ] `lint_docs.py` exit 0

## History / Amendments
- 2026-11-19: 초안. 승인 2026-11-19.
- 2026-11-19 구현: 검사기는 `naming_check.py`의 토큰 방식을 쓰되 자기 `TOKEN_RE`를 갖는다(숫자 구분자, 접두 raw 문자열; 리뷰가 찾음, 같은 결함의 `naming_check.py` 쪽은 KI-060). `detail` 검사는 `inline` 중첩 이름을 잡고 `using namespace`는 건너뛴다. 기존 헤더의 주석 제약 다섯 곳은 KI-061.
