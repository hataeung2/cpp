---
id: 010-11
title: core 실수 방지 도구 — PassKey, ScopeExit, 컴파일 실패 검사
depends_on: []
unblocks: [090-15, 060-01-01]
approved: 2026-11-19
---

# Spec 010-11: core 실수 방지 도구 — PassKey, ScopeExit, 컴파일 실패 검사

## 0. Assumptions (please review)
배경: 사용자 결정(2026-11-19) "사람은 항상 실수한다. 주석으로 금지하는 대신 강제하는 방식으로 프로젝트 전체를 개발한다." 원칙의 단계(1 타입으로 불가능 → 2 동작을 정의해 안전 → 3 오류 값 → 4 근거 있는 주석)는 090-15가 Core 규칙으로 정한다. 이 작업은 그 단계 1과 2를 한 줄로 쓰게 하는 core 도구를 만든다.

| # | Decision | Rejected alternative | Why |
|---|---|---|---|
| 1 | **`core::PassKey<Owner>`**: "이 함수는 `Owner`만 부를 수 있다"를 매개변수 하나로 쓴다. `template <class Owner> class PassKey { friend Owner; PassKey() = default; public: 복사·이동 삭제 };`. 받는 쪽은 `void add(PassKey<detail::BackendAccess>, RecordedCall)`, 부르는 쪽(Owner의 멤버)은 `add({}, call)` | (a) 함수를 `private`으로 두고 클래스 전체를 `friend`; (b) 주석 | (a) friend가 클래스의 모든 private 멤버를 보게 되어 "이 함수 하나만"이 표현되지 않는다. passkey는 한 함수만 연다. (b) 주석은 사람이 놓친다 |
| 2 | **`PassKey`는 복사·이동할 수 없다.** 매개변수는 `{}`로 바로 만들어지므로(복사 없음) 쓰는 데 지장이 없다 | 복사 가능(흔한 passkey 구현) | 복사 가능한 빈 클래스는 trivially copyable이라 `std::bit_cast<PassKey<X>>(빈 구조체)`로 위조된다. 복사를 막으면 그 길이 컴파일 오류가 된다. `reinterpret_cast`와 명시적 인스턴스화 우회는 막을 수 없다(Assumption 6) |
| 3 | **`core::ScopeExit<F>`**: 스코프를 벗어날 때(정상·예외 모두) `F`를 부른다. `release()`로 취소. 복사·이동 불가, CTAD(`ScopeExit guard{[&] { ... }};`). **`F`는 `std::is_nothrow_invocable_v<F>`여야 한다**(concept 제약): 소멸자에서 던지면 `std::terminate`이므로, 던질 수 있는 정리 함수는 컴파일 오류 | (a) 제약 없이 받고 소멸자 `noexcept`; (b) `std::experimental::scope_exit`(Library Fundamentals TS v3) | (a) 던지는 람다를 넣으면 실행 중에 프로그램이 끝난다. 제약이 그 실수를 컴파일 때 잡는다(원칙 단계 1의 본보기). (b) MSVC와 libstdc++ 14에 없다. 사용자는 `noexcept` 람다를 쓰면 된다(`[&]() noexcept { ... }`) |
| 4 | **두 도구 모두 header-only**, `include/atugcc/core/pass_key.hpp`, `include/atugcc/core/scope_exit.hpp`, 모듈 `atugcc.core`가 내보낸다 | `.cpp` 정의 | 템플릿이고 몇 줄이다. 템플릿은 ODR상 헤더에 두어도 안전하다 |
| 5 | **컴파일 실패 검사**(저장소의 첫 사례): `tests/compile_fail/<name>.cpp` 하나가 "컴파일되면 안 되는" 코드 하나. CMake 함수 `atugcc_compile_fail(<name> <regex>)`가 그 파일로 `EXCLUDE_FROM_ALL` 타깃을 만들고, CTest가 `${CMAKE_COMMAND} --build <build dir> --target <타깃>`을 돌려 **빌드 출력이 `<regex>`(기대한 컴파일 오류 문구)와 맞을 때** 통과한다. `PASS_REGULAR_EXPRESSION`을 두면 CTest는 종료 코드를 보지 않으므로, 빌드가 성공하면(오류 문구 없음) 실패, 엉뚱한 오류로 실패하면(문구가 다름) 실패가 된다. label `unit` | (a) `static_assert(!requires { ... })`로 "부를 수 없음"을 컴파일 중에 확인; (b) 검사 없음 | (a) `requires`는 접근 제어를 문맥에 따라 다르게 보고(private 생성자 확인이 구현마다 다름), friend 관계는 `requires`로 확인할 수 없다. 실제 빌드가 가장 확실하다. 정규식은 "엉뚱한 이유로 실패"(오타)를 통과로 보지 않게 한다. MSVC와 Clang의 문구가 다르므로 정규식은 두 문구를 `|`로 묶는다. `cmake --build`는 이미 설정된 빌드 디렉터리를 쓸 뿐이라 preset 규칙(configure는 preset으로만)과 어긋나지 않는다 |
| 6 | **악의는 막지 않는다**: passkey는 실수를 막는다. `reinterpret_cast`, 명시적 인스턴스화의 접근 검사 예외, friend 이름 위조로 뚫린다. 헤더 주석과 090-15의 규칙에 "실수를 막는다. 악의는 프로세스 경계(070-05, L11)가 막는다"를 적는다. friend 이름 위조는 090-15의 검사기가 찾는다 | 모듈 본문에 friend 이름을 숨김 | 모듈 attachment로 이름 위조는 막을 수 있지만 "헤더가 정본, 모듈은 wrapper" 규칙(impl.md §2a)을 이 타입에서만 깨야 하고, 나머지 두 길은 그래도 열려 있다. 얻는 것보다 읽기 비용이 크다 |
| 7 | **시나리오 테스트 없음**: 사용자 흐름이 아니라 도구 둘이다. 패턴·엔진 작업이 아니므로 작업 공통 원칙의 시나리오 요구 대상도 아니다 | — | — |

## 1. Objective
"사람은 실수한다"를 전제로, 공개 API의 제약을 주석이 아니라 컴파일러가 지키게 하는 도구 두 개를 core에 둔다. `PassKey`는 "이 함수는 이 타입만 부른다"를, `ScopeExit`는 "예외가 나도 되돌린다"를 한 줄로 쓰게 한다. 컴파일 실패 검사는 "이 코드는 컴파일되면 안 된다"를 테스트로 고정한다. 첫 사용처는 060-01-01의 `Recorder`다.

## 2. Requirement Details

### 2.1 Public API Surface
- `include/atugcc/core/pass_key.hpp`:
  ```text
  template <class Owner>
  class PassKey {
      friend Owner;
      PassKey() = default;
  public:
      PassKey(const PassKey&) = delete;
      PassKey& operator=(const PassKey&) = delete;
      PassKey(PassKey&&) = delete;
      PassKey& operator=(PassKey&&) = delete;
  };
  ```
  문서 주석: 쓰는 법(받는 쪽, 부르는 쪽), 막는 것(Owner가 아닌 코드의 호출, `bit_cast` 위조), 막지 못하는 것(Assumption 6).
- `include/atugcc/core/scope_exit.hpp`:
  ```text
  template <class F>
    requires std::is_nothrow_invocable_v<F&>
  class [[nodiscard]] ScopeExit {
  public:
      explicit ScopeExit(F f) noexcept(std::is_nothrow_move_constructible_v<F>);
      ~ScopeExit();               // calls f_ unless released
      void release() noexcept;
      // copy and move deleted
  };
  template <class F> ScopeExit(F) -> ScopeExit<F>;
  ```
  `[[nodiscard]]`: 임시 객체로 만들고 버리면(`ScopeExit{[&]() noexcept {...}};`) 바로 실행되는 실수를 경고로 잡는다.
- `modules/atugcc/core.cppm`: `PassKey`, `ScopeExit` export.

### 2.2 Internal Implementation
- `tests/core/test_pass_key.cpp`, `tests/core/test_scope_exit.cpp`.
- `tests/compile_fail/`: `pass_key_outsider.cpp`(Owner가 아닌 함수가 `{}`로 key를 만들어 부름), `pass_key_bit_cast.cpp`(`std::bit_cast`로 위조), `scope_exit_throwing.cpp`(`noexcept`가 아닌 람다로 `ScopeExit`).
- `tests/CMakeLists.txt`: 함수 `atugcc_compile_fail(name regex)`과 세 줄.

### 2.3 Platform Specifics
컴파일러 문구만 다르다. 각 정규식은 MSVC 문구와 Clang 문구를 함께 담는다(구현 때 두 preset에서 실제 문구를 보고 정함, testrecord에 남김).

## 3. C++ Standard Evolution
| Approach | Standard | Description |
|----------|----------|-------------|
| Legacy | C++11/14/17 | 클래스 전체 `friend`, 또는 주석("이 함수는 X만 부를 것"). 정리 코드는 `try`/`catch(...)`로 감싸 다시 던지거나, 매번 RAII 클래스를 손으로 씀. 던지는 정리 함수는 실행 중 `terminate` |
| Modern | C++20 | `requires std::is_nothrow_invocable_v<F&>`로 던지는 정리 함수를 컴파일 오류로. CTAD로 `ScopeExit guard{lambda}`. passkey의 삭제된 복사로 `bit_cast`(C++20) 위조 차단 |
| Latest | C++23 | — |

evolution 페이지: 090-15가 원칙을 정할 때 함께 정한다(이 작업은 페이지를 쓰지 않음).

## 4. Edge Cases
- [x] Thread safety: 상태 없음(`PassKey`), 한 스코프의 객체(`ScopeExit`).
- [x] Resource lifetime: `ScopeExit`은 `F`를 값으로 소유한다. 참조를 캡처한 람다의 대상은 guard보다 오래 살아야 한다(일반 람다 규칙, 주석). 이동 불가라 guard가 스코프 밖으로 나가지 않는다.
- [x] Platform differences: 컴파일러 문구(§2.3).
- [x] Template instantiation: `F`는 concept 제약. `PassKey<Owner>`의 `Owner`는 불완전 타입이어도 된다(friend 선언만).
- [x] ODR: 템플릿, header-only.
- [x] Undefined behaviour: 없음. `release()` 뒤 소멸은 아무것도 하지 않는다.

## 5. Acceptance Criteria
| ID | Criterion | Verified by |
|---|---|---|
| AC-1 | 두 preset에서 경고 없이 빌드되고 전체 테스트가 통과한다 | `build.py --preset windows-x64-debug --test --report`, `linux-x64-debug` 같음 |
| AC-2 | Owner의 멤버는 `{}`로 key를 넘겨 부를 수 있다 | `PassKey.OwnerCanCall` |
| AC-3 | Owner가 아닌 코드의 호출, `bit_cast` 위조, 던질 수 있는 정리 함수는 각각 컴파일되지 않고, 실패 출력이 그 이유와 맞는다 | 컴파일 실패 검사 3개(`compile_fail.*`), 두 preset |
| AC-4 | `ScopeExit`: 정상 종료와 예외 종료 모두 한 번 부름, `release()` 뒤에는 부르지 않음, 중첩된 guard는 역순 | `ScopeExit.*` |
| AC-5 | 컴파일 실패 검사가 헛돌지 않는다: 같은 파일에서 금지된 줄만 지운 판은 빌드된다 | 변이 기록(testrecord): 각 파일의 금지된 줄을 지우면 그 검사가 실패함 |
| AC-6 | `import atugcc.core;`만으로 `PassKey`, `ScopeExit`을 쓴다 | `CoreModule`에 테스트 하나 |

## 6. Out of Scope
- 원칙을 Core 규칙으로, `CONTRACT:` 검사기, 리뷰 체크리스트 — 090-15
- `Recorder`에 적용 — 060-01-01
- 기존 core·pattern 헤더를 이 도구로 바꾸기 — 090-15가 찾은 곳을 KI로

## 7. Dependencies & Backends
없음.

## 8. Documentation Updates
| Document | Section | Change |
|---|---|---|
| [tests/README.md](/tests/README.md) | 테스트 종류 | 컴파일 실패 검사: 파일 위치, `atugcc_compile_fail(name regex)`, 정규식에 두 컴파일러 문구 |
| [test.md](/.agent/rules/test.md) | §2 | 컴파일 실패 검사 한 줄(언제 쓰나: "이 코드는 컴파일되면 안 된다"는 AC) |
| [README.md](/README.md) | core 목록 | `PassKey`, `ScopeExit` 한 줄 |

## 9. Technical Constraints
- Compiler: MSVC (VS 2026) / Clang 20 with libstdc++ 14 (Linux)
- CMake: 4.0+ (C++20 modules always on)
- C++ Standard: C++23 (C++20 minimum)

## 10. Context & References
- [core.cppm](/modules/atugcc/core.cppm), [error.hpp](/include/atugcc/core/error.hpp) (단계 3 도구)
- [060-01-01 spec](/docs/specs/060_01_01_system_contracts.md) — 첫 사용처
- [tools/exercises.py](/tools/exercises.py) — 레슨 과제의 `build = "fail"`(같은 생각, 다른 도구)

## 11. Implementation Plan
- [ ] Step 1: `pass_key.hpp`, `scope_exit.hpp`, `core.cppm` export.
- [ ] Step 2: 단위 테스트 둘, 모듈 테스트 하나.
- [ ] Step 3: `atugcc_compile_fail`과 실패 파일 셋, 두 preset의 문구로 정규식.
- [ ] Step 4: 문서(§8).

## 12. Verification Plan
- [ ] Build, zero warnings, full suite on both presets (`--report`)
- [ ] `--label unit`
- [ ] AC-5 변이: 파일마다 금지된 줄을 지워 그 검사가 실패하는지
- [ ] Scenarios: 없음(Assumption 7)
- [ ] `lint_docs.py` exit 0

## History / Amendments
- 2026-11-19: 초안. 승인 2026-11-19.
- 2026-11-19 (구현 중): Assumption 2의 "복사·이동을 막으면 trivially copyable이 아니다"는 MSVC에서만 맞았다. Clang 20(libstdc++ 14)은 복사·이동이 모두 삭제된 클래스를 여전히 trivially copyable로 보아 `bit_cast` 위조가 컴파일됐다(컴파일 실패 검사가 찾음). `PassKey`에 사용자 정의 소멸자 `~PassKey() {}`를 더해 두 컴파일러 모두에서 막는다. 또 컴파일 실패 검사는 빌드 전에 원본 시각을 갱신한다(`run_compile_fail.cmake`): 예전 시각으로 되돌린 파일이 "최신"으로 보여 오류 문구 없이 실패하던 일을 막음.
- 2026-11-19 (구현 중, U3 리뷰): Assumption 5의 "엉뚱한 이유로 실패하면 통과로 보지 않는다"는 정규식만으로는 맞지 않았다(컴파일러는 첫 오류 뒤에도 계속하므로, 다른 줄의 오류가 있어도 기대한 문구가 나오면 통과). `run_compile_fail.cmake`가 스스로 판정한다: 빌드 실패, 기대한 문구, 그 파일의 모든 오류가 `FORBIDDEN` 줄에 있음. 셋이 맞을 때만 `COMPILE_FAIL_OK`. 검사들은 빌드 디렉터리를 나눠 쓰므로 `RESOURCE_LOCK`.
