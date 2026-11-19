# Test record 060-01: 엔진 backend 구조

- Spec: [060_01_engine_backends.md](/docs/specs/060_01_engine_backends.md), plan: [plan.md](plan.md)
- Branch: `feature/060-01-engine-backends`

## Runs
| Run | Command | Code | Result | Notes |
|---|---|---|---|---|
| R1 | `build.py --preset windows-x64-debug --target atugcc_engine` | U1 + U2 | exit 0, no warnings | 모듈 `engine.cppm` 스캔·빌드 |
| R2 | `build.py --preset windows-x64-debug --gtest-filter "Engine*"` | U1–U3 (첫 판) | 6/6 | |
| R3 | 변이: `include/atugcc/engine/zz_probe.hpp`(`#include <GLFW/glfw3.h>`) 추가 뒤 `atugcc_tests --gtest_filter=EngineHeaders.*` | 임시 파일, 실행 뒤 지움 | `OnlyStdAndAtugccIncludes` FAILED ("Disallowed include … <GLFW/glfw3.h>") | 검사가 헛돌지 않음. 지운 뒤 `include/atugcc/engine/`에는 `error.hpp`만 |
| R4 | R2와 같음 | U3 리뷰 수정 뒤 | 6/6 | |
| R5 | `build.py --preset windows-x64-debug --test --report` | 모든 코드 단위 | exit 0, 70/70, 경고 0 | report `out/test-reports/windows-x64-debug/20261119-084842/`; gtest JSON: EngineError 3, EngineHeaders 2, EngineModule 1, failures 0 |
| R6 | `build.py --preset linux-x64-debug --test --report` (WSL) | 모든 코드 단위 | exit 0, 70/70, 경고 0 | report `out/test-reports/linux-x64-debug/20261119-084842/`; gtest JSON: 위와 같음 |
| R7 | `lint_docs.py` | 모든 문서 단위 | 0 error, 0 warning | |

## Acceptance criteria
| AC | Evidence | Result |
|---|---|---|
| AC-1 | R5, R6: 두 preset 빌드 경고 0, 전체 통과; `git diff --stat main -- vcpkg.json` 비어 있음 | Pass |
| AC-2 | `EngineError.EveryValueHasDistinctNonEmptyName`, `OutOfRangeValueIsUnknown`, `ExpectedCarriesValueOrError` (R5, R6) | Pass |
| AC-3 | `EngineHeaders.ClassifierRejectsThirdPartyAndPlatformHeaders`, `EngineHeaders.OnlyStdAndAtugccIncludes` (R5, R6); R3 변이로 실패하는 것을 확인 | Pass |
| AC-4 | `EngineModule.ErrorTypeThroughModule`: atugcc 헤더 없이 `import atugcc.engine;`만 (R5, R6) | Pass |
| AC-5 | `grep -rn atugcc_engine CMakeLists.txt libs src tests/CMakeLists.txt`: 엔진 타깃 자신(128, 131, 132), install(220), `tests/CMakeLists.txt:36`뿐 | Pass |
| AC-6 | impl.md §5a 규칙 14개(리뷰 확인), todo 060-02·060-04·060-05 노트와 엔진 줄 순서, lib_candidates L02·L10·"정할 것", KI-059, README; R7 | Pass |

Scenario: 없음(spec Assumption 12, 사용자 확인 2026-11-19).

## Reviews
| Unit | Reviewer | Question | Findings | Resolution |
|---|---|---|---|---|
| U1 | codex luna (medium) | §2.1, §2.2, §4 UB 행, AC-3과 맞는가 | none | — |
| U2 | cpp-reviewer | §2.1/§2.2, AC-4, AC-5, D1, D3, impl.md §2a | none; 참고: 스펙 §2.2 "`atugcc_headers`에 링크"와 D3(`atugcc_core` PUBLIC)의 문구 차이 | 스펙 §2.2 문구를 D3에 맞춤 |
| U3 | cpp-reviewer | 각 테스트가 AC를 검사하는가, 헛돌 수 있는가 | 6건: (1) 확장자 없는 서드파티 헤더(`<QWidget>`) 통과, (2) `atugcc/../` 통과, (3) 못 읽은 파일 통과, (4) `.hpp`만 검사, (5) `#include_next` 건너뜀, (6) 열거자 목록을 손으로 적음 | 1–4: lead 수정(표준 헤더 목록, `..` 거부, 읽기 실패는 실패, 모든 파일), 재리뷰 none(plan D4 문구만 고침). 5: MSVC·Clang 공개 헤더에서 쓰지 않음, 수용. 6: 센티널 값이 없어 테스트로 막을 수 없음, `toString`의 `switch`에 `default`가 없어 Clang `-Wswitch`가 빠진 case를 경고함, 수용 |
| U4, U5 | cpp-reviewer | impl.md §5a가 규칙 14개를 모순 없이 담는가, §8 모든 행, Assumption 6·7 | 2건: 규칙 12가 매 프레임 `Startup`·`Shutdown`처럼 읽힘; 030-01을 "규칙 2–9"로 좁힘 | 둘 다 고침(스펙 §2.4 규칙 12도 같은 문구, History 기록), 재리뷰 none |

Cross-family review: U1(위험 단위)은 작성자 agy(Gemini)와 다른 계열 codex luna(GPT)가 리뷰했다.
