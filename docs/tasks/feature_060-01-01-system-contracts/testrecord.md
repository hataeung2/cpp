# Test record 060-01-01: 엔진 시스템 공통 계약

- Spec: [060_01_01_system_contracts.md](/docs/specs/060_01_01_system_contracts.md), plan: [plan.md](plan.md)
- Branch: `feature/060-01-01-system-contracts`

## Runs
| Run | Command | Code | Result | Notes |
|---|---|---|---|---|
| R1 | `build.py --preset <p> --target atugcc_engine`, 두 preset | U1 | exit 0, 경고 0 | `contract_check.py` 0 |
| R2 | `build.py --preset <p> --gtest-filter "Record*:Engine*"`, 두 preset | U1 + U2 첫 판 | 25/25 | EngineError 3, EngineHeaders 2, Recording 4, Recorder 4, RecorderListener 10, EngineModule 2 |
| R3 | `build.py --preset linux-x64-asan --gtest-filter "Record*:Engine*"` | U2 첫 판 | 25/25, ASan 보고 없음 | AC-7 |
| R4 | `build.py --preset <p> --test --label unit`, 두 preset | U3 | 8/8, `compile_fail.recorder_add_outside` 통과 | |
| R5 | 변이 A: FORBIDDEN 줄을 주석으로, 두 preset | U3 | 그 검사만 실패 `COMPILE_FAIL_BAD: compile_fail_recorder_add_outside built` | `atugcc_engine`을 링크하므로 링크까지 성공(D4). 되돌림(`cmp` 같음) |
| R6 | `add` 변이 1(리스너를 꺼내지 않고 바로 부름), `linux-x64-asan`, `RecorderListener*` | U2 수정 뒤, 임시 | `heap-use-after-free` in `SetListenerInsideReplaces` (`test_recording.cpp:209`) | 리뷰가 "실패할 수 없다"고 한 경우가 이제 실패함 |
| R7 | `add` 변이 2(`add` 앞의 `replaced_ = false;` 지움), 같은 preset | 임시 | `CalledAfterAppend`, `CalledOncePerAddInOrder`, `StaysAttachedAfterClear` 등 실패 | 되돌림(`cmp` 같음) |
| R8 | AC-5 변이: `recording.hpp`에 `#include <stdio.h>`, `EngineHeaders.OnlyStdAndAtugccIncludes` | 임시 | 실패 `Disallowed include in …recording.hpp: <stdio.h>`; 되돌린 뒤 `EngineHeaders*` 2/2 | 검사가 새 헤더를 읽는다 |
| R9 | `build.py --preset windows-x64-debug --test --report` | 모든 단위 | exit 0, 74/74, 경고 0 | report `out/test-reports/windows-x64-debug/20261119-154413/` |
| R10 | `build.py --preset linux-x64-debug --test --report` | 모든 단위 | exit 0, 74/74, 경고 0 | report `out/test-reports/linux-x64-debug/20261119-154737/` |
| R11 | `build.py --preset linux-x64-asan --gtest-filter "Record*:Engine*"` | 모든 단위 | 25/25, ASan 보고 없음 | AC-7 (ASan) |
| R12 | `lint_docs.py`, `contract_check.py` | 문서 | 0 error, 0 warning; 0 finding | |

## Acceptance criteria
| AC | Evidence | Result |
|---|---|---|
| AC-1 | R9, R10 | Pass |
| AC-2 | `Recording.ToStringTwoArgs`, `ToStringNoArgs`, `ToStringOneArg`, `Equality` (R9, R10) | Pass |
| AC-3 | `Recorder.KeepsOrder`, `LinesAreToStringOfEach`, `ClearEmpties`, `InterleavedSystemsKeepOneOrder` | Pass |
| AC-4 | `EngineModule.RecordingThroughModule`: `import atugcc.engine;`만으로 `RecordedCall`, `==`, `toString`, `Recorder`, `Recorder::Listener`, `setListener`, `calls`, `lines`, `clear` | Pass |
| AC-5 | `EngineHeaders.OnlyStdAndAtugccIncludes` (R9, R10), R8 | Pass |
| AC-6 | impl.md §5a(머리말, 규칙 6·13, 규칙 15–19), 060-01 History 한 줄, todo 060-02 노트; 리뷰 U4; R12 | Pass |
| AC-7 | `RecorderListener.*` 10개 (R9, R10, R11 ASan), R6, R7 | Pass |
| AC-8 | `compile_fail.recorder_add_outside` (R9, R10), R5 | Pass |

Scenario: 없음(spec Assumption 9).

## Reviews
| Unit | Reviewer | Question | Findings | Resolution |
|---|---|---|---|---|
| U1 | codex luna (high) | 리스너 안의 `clear`·`setListener`·`setListener({})`·예외·바깥 `setListener`·내부 기록이 정의된 동작인가; `swap` noexcept; 엔진 밖에서 `add`; 모듈 export; ODR·include | 1건: `backend_access.hpp`가 `<utility>` 없이 `std::move` | include 보강(`recording.cpp`도), 쓰지 않는 `class Recorder;` 지움 |
| U1 수정 | codex luna (resume) | 위 수정이 닫는가 | none | — |
| U2–U4 | cpp-reviewer | 각 AC 조항에 틀린 구현이면 실패하는 테스트가 있나; 컴파일 실패 검사가 엉뚱하게 통과하나; 문서가 스펙과 맞나 | U2: `SetListenerInsideReplaces`·`DetachInsideStops`가 실행 중인 리스너를 지우는 구현을 못 잡음, `SetListenerOutsideThenAdd`가 `add` 한 번뿐, `back()` 앞 `EXPECT`(사소), `<cstddef>`(사소). U3: none. U4: 규칙 19 "모든 공개 이름"은 `add`·`detail`로 지킬 수 없음, 규칙 13에 logger·recorder 수명 없음, plan 문구 | 리스너가 바꾼 뒤 자기 상태(힙에 있는 64바이트 캡처)를 읽게 함, 두 번 기록, `ASSERT_EQ`, include; 규칙 19에 예외, 규칙 13에 수명; plan. R6·R7로 확인 |
| 수정 | cpp-reviewer (resume) | 수정이 각 지적을 닫는가 | plan 표 U4 칸 하나 | 고침 |

Cross-family: U1(위험 단위)은 agy(Gemini) 작성, codex luna(GPT) 리뷰. U2는 agy 작성, cpp-reviewer(Claude) 리뷰.
