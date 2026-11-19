# Plan 090-15: 실수 방지 원칙 — Core 규칙, CONTRACT 검사기, 리뷰 항목

- Spec: [090_15_mistake_proof_rule.md](/docs/specs/090_15_mistake_proof_rule.md) (approved 2026-11-19)
- Branch: `feature/090-15-mistake-proof-rule`

## Files
- [NEW] `.agent/scripts/contract_check.py` (§2.2)
- [MODIFY] `.agent/scripts/test_agent_scripts.py` — `ContractCheckTest` (AC-1)
- [MODIFY] `.agent/scripts/lint_docs.py` — `check_contracts`, `CORE_LIMIT = 1792` (AC-2, AC-4)
- [MODIFY] `include/atugcc/core/logger.hpp`, `include/atugcc/engine/error.hpp` — 주석 (§2.3, AC-3)
- [MODIFY] `.agent/rules/impl.md` (Core 줄, 새 §1a), `.agent/rules/delegation.md` §8, `docs/agent_start_prompt.md`, `docs/lesson_candidates.md`, `docs/known_issues.md` (§8)

## Design decisions
- D1. 주석 찾기는 `naming_check.TOKEN_RE`의 토큰 방식(리터럴을 먼저 먹으므로 리터럴 안의 문구는 주석으로 보이지 않음). **구현 중 바꿈**(U1 리뷰): 그 패턴은 숫자 구분자(`1'000`)를 문자 리터럴의 시작으로 읽고 접두 raw 문자열(`u8R"(`)을 모른다. 그래서 `contract_check.py`가 두 형식을 더한 자기 `TOKEN_RE`를 갖는다. `naming_check.py`의 같은 결함은 KI-060.
- D2. 금지 문구는 주석 토큰 안의 **줄 단위**로 찾고(블록 주석은 여러 줄), 그 원본 줄 또는 바로 윗줄의 주석 안에 `CONTRACT:`가 있으면 통과. 대소문자 무시는 영어 문구에만 의미가 있다. 문구는 단어 경계로 찾는다(`\b`; 한국어 문구는 부분 문자열).
- D3. `detail` 검사는 주석과 리터럴을 지운 코드에서 `\bnamespace\s+atugcc(\s*::\s*\w+)*\s*::\s*detail\b`. 중첩 형식(`namespace atugcc { namespace core { namespace detail`)은 잡지 않는다: 스펙의 형식(`namespace atugcc…::detail`)만, 나머지는 리뷰. 구현 중 더함(리뷰): `inline` 중첩 이름은 잡고, `using namespace …::detail;`은 아무것도 열지 않으므로 건너뛴다.
- D4. 범위: 문구 검사 `include/`, `modules/`; detail 검사 `lessons/`, `sample/`, `tests/`, `main.cpp`. 확장자는 `naming_check.SUFFIXES`에 `.cc .cxx .hh .hxx .inl .ipp`(리뷰).
- D5. `lint_docs.py`는 `check_lessons`·`check_skills`와 같은 모양의 `check_contracts`로 부르고 모두 ERROR. 루트에 `include/`도 `modules/`도 lessons 등도 없으면 결과가 비어 기존 lint 테스트 fixture에 영향이 없다.

## Units
| Unit | File | Change (what, where, AC) | Check | Risky | Author | Reviewer | Tokens (in / out) | Status |
|---|---|---|---|---|---|---|---|---|
| U1 | `.agent/scripts/contract_check.py` | 검사기 (§2.2, D1–D4) | 저장소에서 exit 1, 두 곳(U4 전) | no | agy flash; review fix lead (small): 자기 `TOKEN_RE`, `inline`, `using`, 확장자 | cpp-reviewer: 7건 → 고침(줄 이음 `\`는 D2로 받아들임); 재리뷰: 고침 확인 | — | done |
| U2 | `.agent/scripts/test_agent_scripts.py` | `ContractCheckTest` (AC-1) | `test_agent_scripts.py` 통과 | no | agy flash; review fix lead (small): 3 tests 더함 | cpp-reviewer: 3건(sample/ 없음, 문구 일부 미검사, U1 결함 미검사) → 테스트 셋 더함; 재리뷰 1건(실패할 수 없는 줄) → 고침 | — | done |
| U3 | `.agent/scripts/lint_docs.py` | `check_contracts`, `CORE_LIMIT` (AC-2, D5) | AC-2 변이 | no | lead (small) | cpp-reviewer: 1건(`test_rule_bundles_gate`가 1536을 기대) → 1792로 | — | done |
| U4 | `include/atugcc/core/logger.hpp`, `include/atugcc/engine/error.hpp` | 주석 (AC-3) | `contract_check.py` exit 0 | no | lead (small) | cpp-reviewer: none | — | done |
| U5 | 규칙·문서 (§8) | AC-4, AC-5 | `lint_docs.py` exit 0; `--print-rules code`·`review` 크기 | no | lead | cpp-reviewer: 1건(§1a 단계 2 예의 "restored") → 고침 | — | done |
