# Test record 090-15: 실수 방지 원칙

- Spec: [090_15_mistake_proof_rule.md](/docs/specs/090_15_mistake_proof_rule.md), plan: [plan.md](plan.md)
- Branch: `feature/090-15-mistake-proof-rule`

## Runs
| Run | Command | Code | Result | Notes |
|---|---|---|---|---|
| R1 | `contract_check.py` | U1, U4 전 | exit 1, 두 곳: `logger.hpp:59` `Do not call`, `engine/error.hpp:4` `must not` | 스펙 Assumption 8이 예상한 두 곳 그대로 |
| R2 | `contract_check.py` | U4 뒤 | exit 0, 0 finding | AC-3 |
| R3 | AC-2 변이: `scope_exit.hpp` 끝에 `// must not be copied`, `lessons/support/console_utf8.cpp` 끝에 `namespace atugcc::core::detail { … }` → `lint_docs.py` | U3 | exit 1, `ERROR … contracts: ban phrase 'must not' …`, `ERROR … contracts: namespace atugcc::core::detail opened outside the library`; 되돌린 뒤 exit 0 | |
| R4 | `test_agent_scripts.py` | U1–U3 리뷰 수정 뒤 | 191 tests OK | `ContractCheckTest` 13 |
| R5 | R4의 `num` 토큰을 끈 `contract_check.py`로 `ContractCheckTest` | 임시, 되돌림 | `test_literals_that_hide_comments`, `test_detail_forms` 실패 | 새 테스트가 리뷰가 찾은 결함을 잡는다 |
| R6 | `subagent_run.py --print-rules <kind>` 다섯 kind | U5 | code 2116, test 6451, lesson 3765, review 3515, research 2120 바이트(≤ 8192); Core 약 1657 바이트(≤ 1792) | AC-4 |
| R7 | `build.py --preset windows-x64-debug --test --report` | 헤더 주석 뒤 | exit 0, 73/73, 경고 0 | report `out/test-reports/windows-x64-debug/20261119-132735/` |
| R8 | `build.py --preset linux-x64-debug --test --report` | 헤더 주석 뒤 | exit 0, 73/73, 경고 0 | report `out/test-reports/linux-x64-debug/20261119-133138/` |
| R9 | `lint_docs.py` | 문서 | 0 error, 0 warning | |

## Acceptance criteria
| AC | Evidence | Result |
|---|---|---|
| AC-1 | `ContractCheckTest` 13개(R4): 태그 없는 문구, 같은 줄·윗줄 태그, 두 줄 위 태그는 무효, 문자열·raw 문자열(접두 포함), 블록 주석 줄 번호, 한국어, 단어 경계, 모든 문구, 숫자 구분자, 리터럴 안의 가짜 태그, `tests/`·`lessons/`·`sample/`·`main.cpp`의 `detail`, `inline`, `using`, 라이브러리 안·주석·문자열의 `detail`, CLI exit; R5 | Pass |
| AC-2 | R3 | Pass |
| AC-3 | R2 | Pass |
| AC-4 | R6, R9 | Pass |
| AC-5 | impl.md §1a, delegation.md §8 항목; 리뷰 U5 | Pass |
| AC-6 | R7, R8 | Pass |

Scenario: 없음(spec Assumption 10).

## Reviews
| Unit | Reviewer | Question | Findings | Resolution |
|---|---|---|---|---|
| U1–U5 | cpp-reviewer | U1 잘못 통과·잘못 실패; U2 실패할 수 없는 테스트; U3 경로·한도·fixture; U4 문구; U5 스펙과 맞는가 | U1 7건: 숫자 구분자가 주석과 `detail`을 숨김, 접두 raw 문자열 안이 코드로 읽힘(문구·가짜 `CONTRACT:`·`detail`), `using namespace`를 정의로 봄, `inline detail` 놓침, `.cc` 등 확장자, 줄 이음 `\`. U2 3건: `sample/` 없음, 문구 일부 미검사, U1 결함 미검사. U3 1건: `test_rule_bundles_gate`가 1536 기대. U5 1건: 단계 2 예의 "restored"가 060-01-01 Assumption 10과 어긋남 | 줄 이음은 D2로 받아들이고 나머지 모두 고침(자기 `TOKEN_RE`, `inline`, `USING_BEFORE_RE`, 확장자, 테스트 3개, 1792, 문장) |
| 수정 | cpp-reviewer (resume) | 수정이 각 지적을 닫는가, 새 토크나이저가 새 잘못 통과·실패를 만드는가 | 1건: 숫자 구분자 테스트 줄에 두 번째 `'`가 없어 옛 코드로도 통과 | `it's fixed`를 더함; R5로 실패함을 확인 |

Cross-family: U1·U2는 agy(Gemini) 작성, cpp-reviewer(Claude) 리뷰.
