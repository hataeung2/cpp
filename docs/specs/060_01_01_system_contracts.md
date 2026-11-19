---
id: 060-01-01
title: 엔진 시스템 공통 계약 — 기록, 로그, 시스템 사이 의존, backend 적합성 테스트
depends_on: [060-01, 010-11, 090-15]
unblocks: [060-02]
approved: 2026-11-19
---

# Spec 060-01-01: 엔진 시스템 공통 계약 — 기록, 로그, 시스템 사이 의존, backend 적합성 테스트

## Prior Round
- 원래 스펙: [060_01_engine_backends.md](/docs/specs/060_01_engine_backends.md) (DONE 2026-11-19)
- 원래 기록: [walkthrough.md](/docs/tasks/feature_060-01-engine-backends/walkthrough.md)
- 다시 여는 이유: 060-01 뒤 검토(사용자 요청 2026-11-19, "시스템이 여러 개로 복사되기 전에 정리")에서 모든 시스템에 복사될 규칙 일곱 가지가 비어 있거나 바뀌기 어려운 모양이었다. 첫 시스템(060-02)이 생기기 전에 고친다.
- 바뀌는 것: impl.md §5a 규칙 6(기록)을 고치고 규칙 15–19를 더함, 공통 타입 `RecordedCall`·`Recorder`를 더함. 060-01 Assumption 4의 "Tracer 이벤트로도 낼지는 각 시스템 작업이 정한다"를 Assumption 2로 바꿈.

## 0. Assumptions (please review)
| # | Decision | Rejected alternative | Why |
|---|---|---|---|
| 1 | **기록은 구조체로 남기고 텍스트는 포매터 하나가 만든다.** `RecordedCall { system, op, args }`(모두 문자열, `args`는 backend가 결정적으로 만든 값), `toString(const RecordedCall&)` → `window.resize(800, 600)`. 기록을 모으는 `Recorder`는 호출자가 만들어 시스템의 설정으로 넘긴다(`.recorder = &recorder`). 여러 시스템이 한 `Recorder`를 나눠 쓰면 시스템을 가로지르는 한 줄의 시간 순서가 된다. 테스트는 `RecordedCall`을 비교하고, 레슨은 `toString` 출력을 본다 | (a) 060-01의 모양: 시스템마다 `recorded()`가 텍스트 줄을 돌려줌; (b) `args`를 `std::variant<int, double, std::string, ...>`로 | (a) 형식을 한 번 바꾸면 그 줄을 비교하는 레슨의 `expect`와 테스트가 한꺼번에 깨진다. 시스템마다 따로 모으면 시스템 사이의 순서(창 이벤트 → 그리기)가 보이지 않는다. (b) 값의 타입은 테스트가 거의 보지 않고, 결정적인 문자열이면 비교·출력 모두에 충분하다. 문자열 하나가 읽기에 가장 단순하다 |
| 2 | **엔진은 Tracer를 모른다. Tracer는 기록을 보여 주는 선택 화면으로, 바깥에서 붙인다.** 엔진의 흐름을 담는 것은 기록(`Recorder`) 하나뿐이다. log는 실패의 진단(무엇이 왜, 자유 문장, 기본으로 꺼짐)이고 흐름을 담지 않는다. Tracer(`atugcc::pattern::viz`, [visualizer.hpp](/include/atugcc/pattern/visualizer.hpp))는 층(core ← libs ← engine) 밖에 있으므로, 엔진 동작을 플레이그라운드의 Events·다이어그램에 보이고 싶은 쪽이 `Recorder`의 리스너(Assumption 10)에 연결 코드를 붙여 `RecordedCall`을 Tracer 이벤트로 옮긴다. 연결 코드는 처음에는 레슨 유닛(첫 엔진 레슨이 만듦)이고, 레슨이 아닌 사용자도 원하면 별도 타깃 `atugcc_engine_trace`(engine + pattern에 의존)로 올린다. 어느 쪽이든 `atugcc_engine`은 바뀌지 않는다 | (a) `<System>Config`에 `tracer` 포인터를 두는 엔진 안의 옵션; (b) Tracer를 `libs/`로 옮김; (c) 층에 pattern을 넣음; (d) Tracer를 아예 쓰지 않고 log로 추적 | (a) 엔진 공개 헤더가 pattern 헤더를 포함해 층이 깨지고(헤더 검사 테스트가 막음), 같은 사건을 남기는 길이 둘(Recorder, Tracer)이 되어 레슨의 그림과 테스트가 어긋날 수 있다. (b) 작업이 크고 이 작업과 상관없는 pattern 레슨을 모두 건드린다. (c) 엔진이 디자인 패턴 시각화 도구에 의존하게 되어 층의 뜻이 흐려진다. (d) log는 실패만 말하고 비교할 수 있는 형태가 아니라, "엔진이 어떻게 동작하는지"를 보여 주지 못한다. 기록이 하나면 Tracer 화면과 테스트가 어긋날 수 없다(사용자 결정 2026-11-19) |
| 3 | **로그는 설정으로 받는다**: 모든 `<System>Config`에 `core::Logger* logger = nullptr`. 없으면 엔진은 로그를 쓰지 않고, 실패는 `Expected`의 오류 값으로만 알린다. `Logger::global()`을 몰래 쓰지 않는다 | (a) 없으면 `Logger::global()`; (b) 엔진이 자기 Logger를 만듦 | (a) `Logger::global()`은 기본 설정(`enableCrashDump = true`, `dumpDir = "log"`)으로 처음 불릴 때 만들어진다. headless 테스트나 레슨에서 엔진을 만들기만 해도 crash dump가 켜지고 `log/` 폴더가 생기면 놀랍다. (b) 로그가 어디로 가는지 사용자가 모르게 된다. 소유하지 않는 포인터 하나가 가장 읽기 쉽다 |
| 4 | **시스템 사이의 의존은 `create` 때 설정으로 넘긴다**: 소유하지 않는 포인터(`RendererConfig{.window = &window}`). 꼭 필요한 의존이 `nullptr`이면 `InvalidConfig`. 의존하는 시스템은 의존받는 시스템보다 먼저 닫혀야 하고, `App`은 더한 역순으로 정리하므로 의존받는 쪽을 먼저 더한다(060-01 규칙 12). 전역 service locator와 싱글톤은 두지 않는다 | (a) 참조 멤버; (b) `std::shared_ptr<Window>`; (c) 전역 registry에서 찾기 | (a) aggregate의 참조 멤버는 기본값이 없어 지정 초기화와 기본값 규칙(060-01 규칙 13)과 맞지 않는다. (b) 수명이 흩어지고 정리 순서가 보이지 않는다. (c) 누가 누구를 쓰는지 코드에서 안 보인다. 설정에 적힌 포인터는 의존이 호출 자리에 보인다 |
| 5 | **backend 적합성 테스트**: 시스템마다 `tests/engine/<system>_conformance.cpp`에 하나의 계약 테스트를 두고, GoogleTest의 값 매개변수(`TEST_P`, `INSTANTIATE_TEST_SUITE_P`)로 `availableBackends()`의 모든 backend에 대해 돈다. 화면이 없는 환경에서 실제 backend를 만들 수 없으면 그 backend는 `GTEST_SKIP()`(이유를 찍음). headless는 언제나 돈다 | 계약 테스트 없이 backend마다 자기 테스트 | 교체 가능한 구조의 약속("backend를 바꿔도 동작이 같다")을 기계가 확인하는 유일한 방법이다. 없으면 headless에서만 통과하는 레슨이 생긴다 |
| 6 | **`EngineError`에 값을 더하는 규칙**: 호출자가 그 값으로 다르게 행동할 때만 더한다. 자세한 사유(어느 필드가 왜 틀렸나, backend의 오류 문구)는 로그로 보낸다(Assumption 3) | 실패 사유마다 값 하나 | 공통 enum에 값이 쌓이면 나중에 시스템별로 나눌 때 모든 `create`의 반환 타입이 바뀐다. 분기하지 않는 값은 enum이 아니라 문구다 |
| 7 | **모듈 export 누락은 테스트가 잡는다**: 공개 엔진 헤더의 모든 공개 이름은 `tests/modules/test_engine_module.cpp`(헤더 없이 `import atugcc.engine;`만)에서 한 번 이상 쓴다. 빠뜨리면 컴파일 오류 | 헤더를 읽어 이름을 뽑는 스크립트 | C++ 선언을 정규식으로 읽는 검사는 틀리기 쉽다. 쓰는 테스트는 컴파일러가 확인한다. 리뷰 체크리스트([delegation.md](/.agent/rules/delegation.md) §8의 모듈 항목)와 겹치지만 기계가 확인한다 |
| 8 | **`Recorder`는 스레드 안전하지 않다.** 기록하는 시스템(창·입력·RHI)은 메인 스레드 전용이다(060-01 규칙 8). 문서 주석에 적는다 | mutex | 쓰는 쪽이 한 스레드뿐이다. 잠금은 읽는 사람에게 "여러 스레드가 쓴다"는 틀린 신호를 준다 |
| 10 | **`Recorder`는 선택 리스너 하나를 받고, 잘못 쓸 길을 주석이 아니라 설계로 없앤다**([090-15](/docs/specs/090_15_mistake_proof_rule.md)의 단계): `setListener(Listener)`, `using Listener = std::move_only_function<void(const RecordedCall&)>`, 빈 `Listener`로 뗌. 리스너 안에서 일어날 수 있는 실수 셋을 이렇게 처리한다. **`add`(무한 재귀) → 단계 1, 컴파일 오류**: `add`는 `core::PassKey<detail::BackendAccess>`를 받으므로 backend(엔진 내부)만 부른다. 사용자 코드는 리스너든 아니든 `add`를 쓸 수 없다. **`clear` → 단계 2, 안전**: 리스너는 호출의 사본을 받으므로 목록을 비워도 받은 값은 살아 있다. **`setListener` → 단계 2, 안전**: `add`는 리스너를 부르는 동안 그것을 꺼내 들고(`ScopeExit`으로 되돌림), 리스너가 새 리스너를 넣었으면 새 것을 남기고 아니면 꺼낸 것을 되돌린다. 예외가 나도 같다. 리스너가 던진 예외는 `add` 밖으로 나가고 호출은 이미 목록에 있다 | (a) 리스너 없음, 끝난 뒤 `calls()`로만 읽음; (b) 리스너 여러 개; (c) `std::function`; (d) 이전 초안: 리스너 안의 `add`·`clear`·`setListener`를 문서 주석으로 금지 | (a) 플레이그라운드는 실행하는 동안 이벤트를 100 ms마다 읽는다([web/README.md](/web/README.md)). 끝난 뒤 읽는 방식으로는 Tracer 연결이 실행 중에 아무것도 보내지 못한다. (b) 여럿이 필요하면 리스너 하나가 나눠 부르면 된다. (c) `move_only_function`(C++23)은 복사할 수 없는 상태를 잡을 수 있고 060-01 §3과 맞는다. (d) 사람은 주석을 놓친다(사용자 2026-11-19). `clear`는 받은 참조를 사라지게 하고 `setListener`는 실행 중인 함수 객체를 지워 둘 다 UB가 될 수 있었다. 사본 하나와 되돌리기 하나로 그 UB가 없어진다. 사본 비용은 리스너가 있을 때만, 경계 호출 단위(프레임당 몇 번)라 문제되지 않는다 |
| 9 | **이 작업이 만드는 코드는 `RecordedCall`, `Recorder`(리스너 포함)와 내부 `detail::BackendAccess`뿐**이다. 3–7은 규칙과 그 규칙을 처음 따를 060-02가 구현한다. 이 작업에도 시나리오 테스트는 없다(060-01 Assumption 12와 같은 이유: 시스템이 없어 흐름이 없다) | 이 작업에서 계약 테스트용 도우미까지 만듦 | 시스템 없이 도우미를 만들면 쓰는 곳 없는 코드가 된다(Core: dead code). 060-02의 계약 테스트가 첫 본보기가 된다 |

## 1. Objective
060-01이 정한 엔진 backend 규칙 중, 모든 시스템에 복사될 부분을 첫 시스템(060-02)이 생기기 전에 바꾸기 쉬운 모양으로 고친다. 기록은 형식이 바뀌어도 레슨·테스트가 깨지지 않게 구조체로, 로그와 시스템 사이 의존은 숨은 전역 없이 설정으로, backend 교체의 약속은 적합성 테스트로 확인한다. 엔진은 층 밖의 Tracer에 의존하지 않는다.

## 2. Requirement Details

### 2.1 Public API Surface
`include/atugcc/engine/recording.hpp`:
```text
struct RecordedCall {
    std::string system;             // "window", "input", "rhi"
    std::string op;                 // the facade or backend operation, camelCase: "pumpEvents"
    std::vector<std::string> args;  // deterministic values: no addresses, no wall-clock time
    friend bool operator==(const RecordedCall&, const RecordedCall&) = default;
};
[[nodiscard]] std::string toString(const RecordedCall& call);  // "window.resize(800, 600)", no args: "window.pumpEvents()"

class Recorder {  // not thread-safe: used on the main thread (060-01 rule 8)
public:
    using Listener = std::move_only_function<void(const RecordedCall&)>;
    void setListener(Listener listener);  // an empty Listener detaches; safe to call from inside the listener
    // Only engine backends can call add (core::PassKey, spec 010-11): user code cannot record,
    // so a listener cannot recurse into add.
    void add(core::PassKey<detail::BackendAccess> key, RecordedCall call);  // appends, then calls the listener with a copy
    [[nodiscard]] const std::vector<RecordedCall>& calls() const noexcept;  // in the order added
    [[nodiscard]] std::vector<std::string> lines() const;                   // toString of each call
    void clear() noexcept;
};
```
- 모듈 `atugcc.engine`이 `RecordedCall`, `Recorder`(그 안의 `Listener` 포함), `toString(const RecordedCall&)`을 내보낸다.
- `clear()`는 목록만 비우고 리스너는 그대로 둔다. 리스너 안에서 불러도 안전하다(리스너는 사본을 받음).
- `detail::BackendAccess`는 공개 헤더에서 선언만 하고 정의는 `src/engine/backend_access.hpp`(설치하지 않는 내부 헤더)에 둔다: `struct BackendAccess { static void record(Recorder&, RecordedCall); };`. backend와 엔진 단위 테스트가 이것을 쓴다.
- `calls()`가 돌려준 참조는 다음 `add` 또는 `clear` 전까지 유효하다(문서 주석).

### 2.2 Internal Implementation
- `src/engine/backend_access.hpp`: `detail::BackendAccess` 정의(위).
- `src/engine/recording.cpp`: `toString`(`system + "." + op + "(" + args를 ", "로 이음 + ")"`), `Recorder`의 멤버.
- `CMakeLists.txt`: `atugcc_engine`의 소스에 `src/engine/recording.cpp`.

### 2.3 Platform Specifics
없음.

### 2.4 impl.md §5a의 변경
- 규칙 6(headless): "받은 경계 호출을 `RecordedCall`로 설정의 `Recorder`에 남긴다(`.recorder`가 `nullptr`이면 남기지 않음). 텍스트는 `toString`만 만든다. 다른 backend도 `Recorder`를 받으면 남길 수 있다."
- 규칙 13(설정 구조체)에 덧붙임: 모든 `<System>Config`에 `core::Logger* logger = nullptr`, `Recorder* recorder = nullptr`.
- 새 규칙 15 **로그**: Assumption 3.
- 새 규칙 16 **시스템 사이 의존**: Assumption 4.
- 새 규칙 17 **적합성 테스트**: Assumption 5.
- 새 규칙 18 **오류 값**: Assumption 6.
- 새 규칙 19 **모듈 테스트**: Assumption 7.
- 머리말에 한 줄: 엔진은 Tracer를 모른다. 엔진의 흐름은 `Recorder` 하나에 담기고, Tracer는 그 리스너에 바깥 연결 코드를 붙여 보여 주는 선택 화면이다(Assumption 2, 10).

## 3. C++ Standard Evolution
| Approach | Standard | Description |
|----------|----------|-------------|
| Legacy | C++11/14/17 | 테스트용 mock 클래스가 호출을 문자열로 쌓고, 테스트는 그 문자열을 그대로 비교한다. 비교 연산자를 손으로 쓴다 |
| Modern | C++20 | `operator==`를 `= default`로 만들어 구조체 비교를 컴파일러에 맡긴다. 지정 초기화로 `{.system = "window", .op = "resize", .args = {"800", "600"}}` |
| Latest | C++23 | 리스너는 `std::move_only_function`: `std::function`과 달리 복사할 수 없는 상태(열린 파일, `unique_ptr`)를 잡을 수 있다 |

evolution 페이지는 새로 쓰지 않는다.

## 4. Edge Cases
- [x] Thread safety: `Recorder`는 한 스레드에서만(Assumption 8). 리스너도 `add`를 부른 스레드에서 불린다.
- [x] Re-entrancy: 리스너 안의 `add`는 컴파일되지 않는다(PassKey). 리스너 안의 `clear`·`setListener`는 정의된 동작이다(Assumption 10). 리스너는 목록에 넣은 뒤 불리므로, 리스너 안에서 `calls()`를 읽으면(`clear`하지 않았다면) 방금 넣은 호출이 마지막에 있다.
- [x] Exceptions: 리스너의 예외는 `add` 밖으로 나가고, 호출은 이미 목록에 남아 있다.
- [x] Resource lifetime: `calls()`의 참조는 다음 `add`·`clear`까지(§2.1 주석). 설정의 `logger`, `recorder`, 의존 포인터는 소유하지 않으며, 가리키는 객체가 시스템보다 오래 살아야 한다(규칙 16, 문서 주석).
- [x] Platform differences: 없음.
- [x] Template instantiation: 템플릿 없음.
- [x] ODR: 정의는 `.cpp`, 헤더에는 선언과 `= default` 비교만.
- [x] Undefined behaviour: 없음. 빈 `system`·`op`도 그대로 찍는다(`.()`), 검사하지 않는다.

## 5. Acceptance Criteria
| ID | Criterion | Verified by |
|---|---|---|
| AC-1 | `atugcc_engine`이 두 preset에서 경고 없이 빌드되고 전체 테스트가 통과한다 | `build.py --preset windows-x64-debug --test --report`, `linux-x64-debug` 같음 |
| AC-2 | `toString`: 인자 둘 → `window.resize(800, 600)`, 인자 없음 → `window.pumpEvents()`, 인자 하나 → `rhi.submit(batch#1)`; 필드가 같은 두 `RecordedCall`은 같고 하나라도 다르면 다르다 | 단위 테스트 `Recording.*` |
| AC-3 | `Recorder`: 더한 순서대로 `calls()`, `lines()`는 각 `toString`, `clear()` 뒤 비어 있음, 두 "시스템"이 번갈아 더하면 그 순서가 그대로 남음 | 단위 테스트 `Recorder.*` |
| AC-4 | `import atugcc.engine;`만으로 `RecordedCall`, `Recorder`, `Recorder::Listener`, `toString(const RecordedCall&)`을 쓴다 | `EngineModule.*`에 테스트 하나(규칙 19의 첫 적용) |
| AC-5 | 새 헤더도 표준·atugcc 헤더만 포함한다 | 기존 `EngineHeaders.OnlyStdAndAtugccIncludes`가 새 헤더를 읽음(헤더 수 2) |
| AC-6 | impl.md §5a에 §2.4의 변경이 모두 있고, 060-01 스펙 History에 이 sub-spec 한 줄이 있다 | 문서 리뷰 + `lint_docs.py` exit 0 |
| AC-7 | 리스너: `add`마다 한 번, 더한 순서대로, 목록에 넣은 뒤에 불리고 호출의 사본을 받음; 빈 `Listener`로 떼면 더는 불리지 않음; `clear()` 뒤에도 붙어 있음; 복사할 수 없는 상태(`std::unique_ptr`)를 잡은 람다를 받음; 리스너 안의 `clear()`는 안전하고 받은 값은 그대로; 리스너 안의 `setListener(새 것)` 뒤 다음 `add`는 새 것을 부르고, 리스너 안의 `setListener({})` 뒤에는 아무것도 부르지 않음; 리스너가 던지면 예외가 `add` 밖으로 나오고 호출은 목록에 남으며 리스너는 그대로 붙어 있음 | 단위 테스트 `RecorderListener.*`(ASan preset `linux-x64-asan`에서도) |
| AC-8 | 엔진 밖 코드는 `Recorder::add`를 부를 수 없다 | 컴파일 실패 검사 `compile_fail.recorder_add_outside`(010-11의 방식) |

## 6. Out of Scope
- 첫 적합성 테스트, `logger`·`recorder` 설정을 처음 쓰는 시스템 — 060-02
- `Recorder` 리스너 → Tracer 연결 코드 — 첫 엔진 레슨(레슨 유닛)
- 연결 코드를 별도 타깃 `atugcc_engine_trace`로 올리기 — 레슨이 아닌 사용자가 원할 때(새 KI, DEFERRED, 조건: "레슨 밖에서 엔진 동작을 Tracer로 보고 싶은 요구")
- Tracer를 `libs/`로 옮기기, 엔진 설정에 `tracer` 옵션 — 하지 않음(Assumption 2)
- 시간 소스, `FixedUpdate` 누적기, 이동된 facade의 동작, GLFW·SDL3 선택 — 060-02

## 7. Dependencies & Backends
없음.

## 8. Documentation Updates
| Document | Section | Change |
|---|---|---|
| [impl.md](/.agent/rules/impl.md) | §5a | §2.4 |
| [060_01_engine_backends.md](/docs/specs/060_01_engine_backends.md) | History | "060-01-01: 기록을 구조체로, 로그·의존·적합성 테스트·오류 값·모듈 테스트 규칙, Tracer 미사용" 한 줄 (원래 스펙의 History는 고칠 수 있는 유일한 곳, spec.md §4) |
| [agent_todo.md](/docs/agent_todo.md) | Phase 6 | 060-01-01 줄, 060-02 노트에 "첫 적합성 테스트" |

## 9. Technical Constraints
- Compiler: MSVC (VS 2026) / Clang 20 with libstdc++ 14 (Linux)
- CMake: 4.0+ (C++20 modules always on)
- C++ Standard: C++23 (C++20 minimum)

## 10. Context & References
- [060-01 spec](/docs/specs/060_01_engine_backends.md) Assumptions 4, 9, 12, 13, 16
- [error.hpp](/include/atugcc/engine/error.hpp), [engine.cppm](/modules/atugcc/engine.cppm)
- [logger.hpp](/include/atugcc/core/logger.hpp) — `Logger::global()`과 기본 `Config`
- [visualizer.hpp](/include/atugcc/pattern/visualizer.hpp) — Tracer

## 11. Implementation Plan
- [ ] Step 1: `include/atugcc/engine/recording.hpp`, `src/engine/recording.cpp`, `CMakeLists.txt` 소스 한 줄, `engine.cppm` export.
- [ ] Step 2: 단위 테스트 `tests/engine/test_recording.cpp`(AC-2, AC-3), `EngineModule` 테스트 하나(AC-4).
- [ ] Step 3: 문서(§8).

## 12. Verification Plan
- [ ] Build, zero warnings, full suite: `py -3 .agent/scripts/build.py --preset windows-x64-debug --test --report`, `linux-x64-debug` 같음
- [ ] Unit: `--gtest-filter "Record*:Engine*"` (`Recording`, `Recorder`, `RecorderListener`, `EngineModule`, `EngineHeaders`)
- [ ] Scenarios: 없음(Assumption 9)
- [ ] 문서 gate: `py -3 .agent/scripts/lint_docs.py` exit 0
- [ ] Every AC row has its evidence in `testrecord.md`

## History / Amendments
- 2026-11-19: 초안. 승인 2026-11-19.
- 2026-11-19: 사용자 결정(실수 방지 원칙, 090-15)으로 Assumption 10을 고쳐 씀: 주석 금지 대신 `add`는 PassKey(010-11), 리스너는 사본, `setListener`는 `ScopeExit`으로 되돌림. AC-7 보강, AC-8 추가, `depends_on`에 010-11·090-15. 승인 대기.
- 2026-11-19: 사용자 논의 뒤 Assumption 2를 "Tracer는 바깥에서 붙이는 선택 화면"으로 고쳐 쓰고(거절한 대안에 엔진 안 `tracer` 옵션과 log만으로 추적을 더함), 리스너(Assumption 10, §2.1, AC-7)를 더함. 승인 대기.
- 2026-11-19 구현: 규칙 19에 예외(`core::PassKey`를 받는 멤버와 `detail` 이름은 모듈 테스트에서 쓸 수 없다, 리뷰), 규칙 13에 `logger`·`recorder`의 수명(§4). 컴파일 실패 검사는 `atugcc_engine`을 링크해 변이 A가 링크까지 성공한다. 단계 4 주석 둘(스레드, `calls()` 참조)에 `CONTRACT:` 이유(090-15).
