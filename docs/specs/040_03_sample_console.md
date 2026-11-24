---
id: 040-03
title: main.cpp를 예제 콘솔로 (이름으로 고르는 데모 표), adefine.hpp 제거, 엔진 CMakeLists 분리
depends_on: []
unblocks: []
approved: 2026-11-23  # 사용자: "굳 이대로 승인할게."
---

# Spec 040-03: main.cpp를 예제 콘솔로 (이름으로 고르는 데모 표), adefine.hpp 제거, 엔진 CMakeLists 분리

## 0. Assumptions (please review)
방향(사용자 2026-11-23): "main.cpp도 최초에 여러 개 예제를 순서대로 나열만 하고 만 상태인데 ... console 프로그램에 각각의 core 기능, 패턴들을 넣어가면서 해봐도 될까? playground와는 달리 그냥 cpp 프로젝트의 main.cpp인거지. 엔진용 CMakeLists.txt는 또 따로 다른 폴더에 두고." `adefine.hpp`는 `main.cpp`(매크로 하나)와 `sample/double_dispatch.hpp`(include만, 쓰는 것 없음) 두 곳만 쓴다.

| # | Decision | Rejected alternative | Why |
|---|---|---|---|
| 1 | **`main.cpp`는 루트에 그대로 두고, 맨 위에 데모 표 하나**: `struct Demo { std::string_view name; std::string_view summary; int (*run)(Args); }`, `constexpr Demo demos[] = {...}`. 실행은 `atugcc_sample <name> [args...]`; 인자 없이 실행하면 표를 출력한다 | (a) 지금처럼 주석으로 켜고 끄기; (b) 데모마다 `sample/demos/<name>.cpp` 한 파일과 자동 등록 | (a) 하나를 보려면 다시 빌드해야 하고, 주석 속 호출이 썩는다(KI-023: 없어진 `astate::stateChangeSample()`, `observer::observerSample()`). (b) KI-023: 패턴 헤더가 `inline` 없는 함수를 헤더에 정의해 두 번역 단위가 include하면 링크가 깨진다. 자동 등록(static 초기화)은 한 곳에서 목록이 안 보인다(사용자 선호: 한 곳에서 읽히는 쪽) |
| 2 | **데모 함수도 `main.cpp` 안에**, 표 아래에 묶음(core / patterns / samples) 순서로. 각 데모는 `static int demoXxx(Args args)`, `Args = std::span<const std::string_view>` | 데모를 `sample/`의 헤더로 | 위 1(b)와 같은 이유. 데모가 길어지면 그 내용이 `sample/`의 헤더로 가고 `main.cpp`에는 호출만 남는다(지금 `sample/cond_var.hpp`처럼) |
| 3 | **처음 데모 목록** (지금 `main.cpp`의 것을 그대로 옮김, 새 데모 코드는 쓰지 않음): `log`(argv 기록, 스레드 두 개, `[threads msgs]`이면 stress), `dump`(`--prepare-dump <path>`, `--dump-now`, `--trigger-segfault`), `libs`(shape STATIC, sound SHARED), `cond-var`, `double-dispatch`, `factory`, `decorator`, `command`, `injection`, `iterator`, `hardware`(`sample/general_structure`), `postgres`(`ATUGCC_ENABLE_PQXX`일 때만) | State·Observer 데모를 새로 쓰기 | State·Observer는 020-01에서 `atugcc::pattern::*`로 옮겨져 sample 함수가 없다. 새 데모는 사용자가 이 콘솔에서 직접 더할 몫이다(요청의 취지). 표에 한 줄 + 함수 하나면 된다 |
| 4 | **`all`**: 안전한 데모(크래시·외부 DB 없는 것)를 차례로 실행. `dump --trigger-segfault`와 `postgres`는 빠진다 | 없음 | 아래 5의 CTest 한 줄이 이것을 쓴다 |
| 5 | **CTest 스모크 하나**: `sample.all`(label `sample`), `ATUGCC_BUILD_SAMPLES`와 `ATUGCC_BUILD_TESTS`가 모두 켜졌을 때만. 함께 `sample.list`(인자 없이 실행, exit 0)와 `sample.unknown`(모르는 이름, exit 2를 기대: `WILL_FAIL`) | 테스트 없이 수동 실행만 | 콘솔이 다시 썩지 않게 막는 가장 작은 장치. 데모 이름을 CMake에 다시 적지 않는다(`all` 하나) |
| 6 | **`adefine.hpp`를 지운다**. `main.cpp`는 `#include "atugcc/core/memory_dump.hpp"`와 `alog::MemoryDump md;`를 직접 쓴다. `sample/double_dispatch.hpp`에서는 include 줄을 지운다 | 남겨 둠 | 쓰는 곳이 둘뿐이고 매크로는 한 줄짜리다. 파일 주석이 스스로 "transitional, remove after Spec 05/06"이다(두 작업 모두 DONE). `aformat`을 쓰는 곳은 없다 |
| 7 | **`using namespace std;`를 `main.cpp`에서 지운다**(sample 헤더 include 뒤, 파일 범위에 있음) | 그대로 | 데모 함수가 같은 파일에 모이면 이름 충돌 위험이 커진다(040-01의 `Rectangle` 사례). sample 헤더가 필요로 하면 그 헤더에 `std::`를 붙인다 |
| 8 | **엔진 타깃을 `src/engine/CMakeLists.txt`로 옮긴다**. 루트에는 `add_subdirectory(src/engine)` 한 줄. 모듈은 `FILE_SET CXX_MODULES BASE_DIRS ${PROJECT_SOURCE_DIR}/modules FILES ${PROJECT_SOURCE_DIR}/modules/atugcc/engine.cppm`. `install(TARGETS ... atugcc_engine ...)`은 루트에 그대로 | (a) 새 최상위 폴더 `engine/`; (b) core도 `src/core/CMakeLists.txt`로 함께 | (a) 이 저장소는 층을 `include/`·`src/`·`modules/` 아래 폴더로 나눈다(`src/engine/`이 이미 있음). `engine/`을 따로 두면 엔진 파일이 세 곳 + 하나가 된다. (b) 요청은 엔진뿐이고, core는 루트의 옵션·플랫폼 분기와 엮여 있다. 엔진은 060 작업마다 소스·backend가 늘어 루트를 붐비게 하는 쪽이다. core 분리는 필요해지면 KI로 |
| 9 | **070-04의 범위를 고친다**: "main.cpp 샘플 이전"을 지우고 "`main.cpp` 데모 중 레슨으로 옮길 것을 고른다"로. `main.cpp`는 레슨으로 비울 대상이 아니라 계속 쓰는 콘솔이다. KI-023 **Next**의 "070-04 removes the dead calls"는 이 작업이 한다(죽은 주석 호출을 지움) | 그대로 둠 | 계획 문서가 코드와 어긋나면 그 작업의 결함이다(템플릿 §8) |
| 10 | **CLI 형식이 바뀐다**: `atugcc_sample --prepare-dump p --trigger-segfault` → `atugcc_sample dump --prepare-dump p --trigger-segfault`. 옛 형식은 받지 않는다 | 옛 플래그를 그대로 받기 | 쓰는 곳은 DONE 스펙 [09_001](/docs/specs/09_001_dump_format.md)의 실행 예시 한 줄뿐이고, 끝난 스펙은 기록이라 고치지 않는다(spec.md §4). 두 형식을 받으면 분기가 하나 더 생긴다 |

## 1. Objective
`main.cpp`를 주석으로 켜고 끄는 예시 나열에서, 이름으로 데모를 골라 실행하는 콘솔로 바꾼다. 사용자는 표에 한 줄, 함수 하나를 더해 core 기능과 패턴을 바로 실습한다(플레이그라운드·레슨과 달리 manifest·테스트 의무가 없는 자유 실습장). 함께, 쓰임이 끝난 `adefine.hpp`를 지우고, 엔진 타깃을 루트 `CMakeLists.txt`에서 `src/engine/CMakeLists.txt`로 분리한다.

## 2. Requirement Details

### 2.1 Public API Surface
- `include/atugcc/core/adefine.hpp` 삭제(설치 헤더에서 빠짐). 다른 공개 API 변화 없음.
- 실행 파일 `atugcc_sample`:
  - `atugcc_sample` → 데모 이름과 한 줄 설명 표, exit 0.
  - `atugcc_sample <name> [args...]` → 그 데모의 반환값.
  - `atugcc_sample all` → 안전한 데모를 표 순서대로, 하나라도 0이 아니면 그 값.
  - 알 수 없는 이름 → stderr에 표, exit 2.

### 2.2 Internal Implementation
- `main.cpp`: include → `Args`/`Demo` → `constexpr Demo demos[]` → 데모 함수(core, patterns, samples 순) → `main()`. `main()`은 `alog::MemoryDump md;`를 먼저 만들고(크래시 핸들러 등록) 인자를 `std::vector<std::string_view>`로 바꿔 데모를 찾는다.
- 표 안의 함수 포인터가 뒤에 정의된 함수를 가리키도록 데모 함수는 표 앞에 선언만 두거나, 표를 `main()` 바로 위로 둔다(구현 단계에서 읽기 쉬운 쪽; 기본은 함수 정의 → 표 → `main()`).
- `all`이 건너뛸 데모: `Demo`에 `bool inAll` 필드.
- 루트 `CMakeLists.txt`: 엔진 블록(주석 포함) → `add_subdirectory(src/engine)`. 샘플 블록에 스모크 테스트 3개(§0-5).

### 2.3 Platform Specifics
`dump --trigger-segfault`는 지금과 같이 두 플랫폼 모두 null 쓰기. Windows에서 `sound` DLL은 `bin/`에 놓여 그대로 실행된다(040-01). CTest 스모크는 두 preset 모두에서 실행.

## 3. C++ Standard Evolution
N/A (사용하는 것은 `std::span`, `std::string_view`, `constexpr` 배열 — 이미 레슨이 다룸)

## 4. Edge Cases
- [x] Thread safety: `log` 데모의 스레드는 지금처럼 join 후 반환. 데모 사이에 남는 스레드 없음.
- [x] Resource lifetime: `Args`는 `main()`의 `std::vector<std::string_view>`(argv를 가리킴)를 보는 span이라 데모 실행 내내 유효. `MemoryDump md`는 `main()` 끝까지.
- [x] Platform differences: 위 2.3. `postgres`는 `#ifdef ATUGCC_ENABLE_PQXX`로 표 줄째 빠진다.
- N/A Template / concepts: 없음.
- [x] ODR: 모든 패턴 헤더를 `main.cpp` 한 번역 단위에서만 include(KI-023이 고쳐질 때까지의 제약, §0-2).
- [x] UB: `--trigger-segfault`의 null 쓰기는 크래시 핸들러 시험용 의도된 UB로, `all`에서 빠지고 명시적으로 요청할 때만.

## 5. Acceptance Criteria

| ID | Criterion | Verified by |
|---|---|---|
| AC-1 | `include/atugcc/core/adefine.hpp`가 없고, 저장소(docs 기록 제외)에 `adefine`, `REGISTER_MEMORY_DUMP_HANDLER`, `aformat`이 나오지 않는다 | `git grep` (docs/ 제외) 결과 없음 |
| AC-2 | `atugcc_sample`이 인자 없이 데모 표를 출력하고 exit 0, 모르는 이름이면 exit 2 | CTest `sample.list`, `sample.unknown` |
| AC-3 | `atugcc_sample all`이 §0-3의 안전한 데모를 모두 실행하고 exit 0 | CTest `sample.all` |
| AC-4 | `atugcc_sample dump --prepare-dump <p> --dump-now`가 DUMP-V2 파일을 쓰고 `tools/read_dump.py`가 읽는다 | 수동 실행 기록(testrecord) |
| AC-5 | 엔진 타깃이 `src/engine/CMakeLists.txt`에 있고 루트에는 `add_subdirectory(src/engine)`만; 전체 suite와 install이 전과 같다 | 두 preset 빌드·`ctest` 통과, `cmake --install` 후 `lib/cmake/atugcc`에 `atugcc_engine` export와 `engine.cppm` 존재 |
| AC-6 | 두 preset에서 경고 없이 빌드, 전체 suite 통과, docs gate 0 error | `build.py --preset windows-x64-debug --test`, `linux-x64-debug`, `lint_docs.py` |

## 6. Out of Scope
- State·Observer 등 새 데모 작성 — 사용자가 이 콘솔에서 직접 (요청의 취지)
- 패턴 헤더의 네임스페이스·`inline` 정리 — KI-023 (각 패턴 작업)
- core 타깃의 `src/core/CMakeLists.txt` 분리 — 필요해지면 KI
- `atugcc_pattern_example`(`src/pattern/example_visualizer.cpp`)를 콘솔 데모로 합치기 — 070-04

## 7. Dependencies & Backends
none

## 8. Documentation Updates

| Document | Section | Change |
|---|---|---|
| [README.md](/README.md) | 샘플 실행 설명(있으면) | `atugcc_sample <name>` 사용법, 데모 더하는 법(표 한 줄 + 함수) |
| [tests/README.md](/tests/README.md) | label 목록 | `sample` label과 `sample.*` 세 테스트 |
| [docs/agent_todo.md](/docs/agent_todo.md) | Phase 4, 070-04 줄 | 040-03 줄; 070-04 범위 문구(§0-9) |
| [docs/known_issues.md](/docs/known_issues.md) | KI-023 | 죽은 주석 호출을 040-03이 지웠다고 고침 |
| `.vscode/launch.json` | `atugcc_sample` 두 구성 | `args`에 데모 이름 예시(`["iterator"]`) |

## 9. Technical Constraints
- Compiler: MSVC (VS 2026) / Clang 20 with libstdc++ 14 (Linux)
- CMake: 4.0+ (C++20 modules always on)
- C++ Standard: C++23 (C++20 minimum)

## 10. Context & References
- [main.cpp](/main.cpp), `include/atugcc/core/adefine.hpp` (이 작업이 지움), [double_dispatch.hpp](/sample/double_dispatch.hpp)
- [CMakeLists.txt](/CMakeLists.txt) 엔진 블록(060-01), 샘플 블록, install
- [040-01 spec](/docs/specs/040_01_shape_sound_to_sample.md) (sample/libs 구조)
- KI-023 ([known_issues.md](/docs/known_issues.md))

## 11. Implementation Plan
- [ ] Step 1: `adefine.hpp` 삭제, `double_dispatch.hpp` include 제거, `main.cpp`에 `memory_dump.hpp`
- [ ] Step 2: `main.cpp`를 데모 표 + 데모 함수 + `main()`으로 다시 씀(§0-1..4, 7), 죽은 주석 호출 제거
- [ ] Step 3: CTest 스모크 3개(§0-5)
- [ ] Step 4: 엔진 블록을 `src/engine/CMakeLists.txt`로(§0-8)
- [ ] Step 5: 문서(§8)

## 12. Verification Plan
- [ ] Build, zero warnings, full suite: `py -3 .agent/scripts/build.py --preset windows-x64-debug --test --report`, `linux-x64-debug` 같게
- [ ] `py -3 .agent/scripts/build.py --preset <p> --label sample`
- [ ] AC-4 수동 실행, AC-5 install 확인
- [ ] Every AC row has its evidence in `testrecord.md`

## History / Amendments
- 2026-11-23 (구현 중, lead): §0-3의 `hardware` 데모를 뺐다. `sample/general_structure/hardware_interfacing_system.hpp`는 전에 어디서도 include되지 않아 한 번도 빌드된 적이 없고, include하면 MSVC에서 컴파일되지 않는다(KI-063). §0-3의 원칙("새 데모 코드는 쓰지 않음")대로 고치지 않고 뺐다.
- 2026-11-23 (구현 중, lead): §0-5의 `sample.unknown`은 `WILL_FAIL` 대신 `PASS_REGULAR_EXPRESSION "unknown demo: no-such-demo"`. `WILL_FAIL`은 크래시도 통과시킨다. 그 문구는 exit 2 경로에서만 나오고, exit 코드 2는 AC-2 수동 실행으로 확인한다.
- 2026-11-23 (구현 중, 사용자 결정 "이 작업에서 고침"): `sample/cond_var.hpp`를 고쳤다(spec 범위 밖). `cond-var` 데모가 `sample.all`에서 처음 실행되자 `linux-x64-tsan`이 data race를 보고했다: lock 없는 `q_.push()`와 `door_`를 잡은 `cv_.wait` 조건의 `q_.size()`. push 다섯 줄을 `std::lock_guard lock(door_)` 블록에 넣었다.
