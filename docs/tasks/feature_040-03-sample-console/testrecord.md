# Test record 040-03: main.cpp를 예제 콘솔로, adefine.hpp 제거, 엔진 CMakeLists 분리

- Spec: [040_03_sample_console.md](/docs/specs/040_03_sample_console.md), plan: [plan.md](plan.md)
- Branch: `feature/040-03-sample-console`

## Runs
| Run | Command | Code | Result | Notes |
|---|---|---|---|---|
| R1 | `build.py --preset windows-x64-debug --target atugcc_sample` | U2 첫 판 | 빌드 실패 | 오류는 모두 `sample/general_structure/hardware_interfacing_system.hpp`(한 번도 빌드된 적 없음) → `hardware` 데모 뺌, KI-063 |
| R2 | 같은 빌드 후 `atugcc_sample`, `no-such-demo`, `log 2 x`, `all` 직접 실행 | U2 | exit 0 / 2 / 2 / 0 | 표 10줄; `all`은 데모 10개 머리줄, 6.2 s |
| R3 | `build.py --preset windows-x64-debug --label sample` | U2 + U3 | 3/3 | `sample.list`, `sample.all`, `sample.unknown` |
| R4 | `atugcc_sample dump --prepare-dump <scratch>/manual.dump --dump-now`, `py -3 -I tools/read_dump.py` | U2 | exit 0; `# Event-Type: manual`, `# Event-Code: 0` | AC-4 |
| R5 | `atugcc_sample dump --prepare-dump <scratch>/crash.dump --trigger-segfault`, `read_dump.py` | U2 | 크래시(의도), `# Event-Type: exception`, `# Event-Code: 3221225477` (0xC0000005) | 크래시 경로가 그대로 동작 |
| R6 | `build.py --preset windows-x64-debug --test --report` | U1–U4 | exit 0, 77/77, 경고 0 | report `out/test-reports/windows-x64-debug/20261123-154649/` (sample 3) |
| R7 | `build.py --preset linux-x64-debug --test --report` | U1–U4 | exit 0, 77/77, 경고 0 (Clang 20.1.2) | report `out/test-reports/linux-x64-debug/20261123-154429/`; U2 리뷰의 `-Wnull-dereference` 우려는 경고 없음 |
| R8 | `cmake --install out/build/windows-x64-debug --prefix <scratch>/inst` | U3 | `include/atugcc/engine.cppm`, `lib/cmake/atugcc/atugccTargets.cmake`에 `atugcc_engine` 6회, `cxx-modules/target-atugcc__engine-Debug.cmake`; `adefine.hpp` 없음 | AC-5 |
| R9 | 변이: `demoLibs`가 1을 반환, `windows-x64-debug --label sample` | 임시 | `sample.all` 실패, 나머지 통과; 되돌림(`cmp` 같음) | `sample.all`은 실패할 수 있다 |
| R10 | `build.py --preset linux-x64-tsan --label sample --report` | U1–U4 | `sample.all` 실패: `WARNING: ThreadSanitizer: data race`, `sample/cond_var.hpp:31`(push, lock 없음) ↔ `:75`(wait 조건 `q_.size()`) | 원래 있던 race. 사용자 결정 "이 작업에서 고침" → U5 |
| R11 | `build.py --preset linux-x64-asan --label sample --report` | U1–U4 | 3/3, ASan·UBSan 보고 없음 | report `out/test-reports/linux-x64-asan/20261123-155530/` |
| R12 | `build.py --preset linux-x64-tsan --label sample --report` | U5 | 3/3, TSan 보고 없음 | |
| R13 | `build.py --preset <p> --label sample --report`, windows-x64-debug와 linux-x64-debug | U5 | 둘 다 3/3, 경고 0 | U5는 `atugcc_sample`만 바꾸므로(`cond_var.hpp`를 include하는 것은 `main.cpp`뿐) 전체 suite는 R6, R7을 쓴다 |
| R14 | `git grep -n "adefine\|REGISTER_MEMORY_DUMP_HANDLER\|aformat" -- ':!docs'` | U1, U2 | 결과 없음 (exit 1) | AC-1 |
| R15 | `lint_docs.py`, `contract_check.py`, `naming_check.py` | 문서, 전체 | 0 error / 0 warning; 0 finding; naming 2건은 main에 원래 있던 것(KI-060) | |

## Acceptance criteria
| AC | Evidence | Result |
|---|---|---|
| AC-1 | R14; `include/atugcc/core/adefine.hpp` 삭제(git `D`); R8에서 설치되지 않음 | Pass |
| AC-2 | `sample.list`, `sample.unknown` (R3, R6, R7); exit 2는 R2 | Pass |
| AC-3 | `sample.all` (R6, R7, R11, R12); 실패할 수 있음 R9 | Pass |
| AC-4 | R4 (R5는 크래시 경로 추가 확인) | Pass |
| AC-5 | `src/engine/CMakeLists.txt`, 루트 `add_subdirectory(src/engine)`; R6, R7 전체 suite; R8 install | Pass |
| AC-6 | R6, R7 경고 0, 전체 통과; R13; R15 | Pass |

## Reviews
| Unit | Reviewer | Question | Findings | Resolution |
|---|---|---|---|---|
| U2 | codex luna (high) | `main.cpp`가 §0-1..4, 7, 10 / D1–D7과 맞나; span 수명, 스레드 join, exit 코드, 경고, 죽은 코드 | 1: null 쓰기에 Clang `-Wnull-dereference` 가능성(빌드로 확인 안 함) | R7에서 경고 0: 해당 없음 |
| U3 | codex luna (medium) | 엔진 이동 후 같은 소스·모듈 셋·install; `sample.*` 조건·launcher·label | none | — |
| U4 | cpp-reviewer | 문서가 §8과 최종 코드에 맞나 | 3: KI-063 줄 번호(34, 37, 41; 선언 79), `using namespace std;`는 파일 범위(16행), README "`safe` demo" | 셋 다 고침 |
| U5 | codex luna (high) | race가 없어졌나, deadlock 없나, 남은 비동기 접근 | none | — |
| U1 | cpp-reviewer (U4 안에서 AC-1 grep) | — | — | R14 |

## Revision 1 — 2026-11-23
U5(`sample/cond_var.hpp`) 뒤 다시 실행: R12(TSan 3/3), R13.
