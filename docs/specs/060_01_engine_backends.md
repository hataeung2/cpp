---
id: 060-01
title: atugcc::engine 교체 가능한 백엔드 구조 — 층, backend 규칙, 엔진 타깃 뼈대
depends_on: []
unblocks: [060-02, 060-03, 060-05, 060-06, 060-07, 060-08, 060-09, 060-10, 030-01]
approved: 2026-11-19
---

# Spec 060-01: atugcc::engine 교체 가능한 백엔드 구조 — 층, backend 규칙, 엔진 타깃 뼈대

## 0. Assumptions (please review)
2026-11-18 재검토(§History). 이전 초안의 결정 중 무엇을 바꿨는지는 각 행의 "Rejected alternative"에 적었다.

| # | Decision | Rejected alternative | Why |
|---|---|---|---|
| 1 | **이 작업은 구조와 뼈대만 만든다**: 엔진 층의 규칙(§2.4), `atugcc_engine` 라이브러리 타깃, 모듈 `atugcc.engine`, 엔진 공통 오류 타입, 공개 헤더 위생 검사. 서드파티 라이브러리는 하나도 더하지 않는다. 각 기능 작업(060-02 창·루프, 060-06 RHI …)이 자기 라이브러리를 이 규칙대로 더한다 | 이전 초안: 이 작업에서 GLFW·EnTT·GLM을 들이고 `GlfwWindow`, `EcsWorld`, `engine_app`, 60 Hz 루프까지 구현 | 그 단계들은 060-02(창·루프), 060-05(ECS), 060-04(수학)의 일이다. 한 작업이 넷을 하면 리뷰 단위가 커지고 todo의 작업들이 빈 껍데기가 된다(Core: "Change only what the task names") |
| 2 | **backend 선택: 시스템마다 공개 facade 클래스 하나 + `src/` 안의 순수 추상 backend 인터페이스.** facade는 PIMPL(`std::unique_ptr<Impl>`)로 backend를 들고, `create(Config)`가 `Expected<Facade>`를 돌려준다. 어떤 backend를 빌드에 넣을지는 CMake 옵션, 그중 무엇을 쓸지는 실행 때 `Config`가 정한다 | (a) concept + 템플릿(`template<WindowSystem W> class App`); (b) `std::variant<GlfwWindow, HeadlessWindow>` | (a) backend 타입이 사용자 코드의 템플릿 인자로 새어 나와, 공개 헤더가 backend 헤더를 포함해야 하고 컴파일 시간 이점(이전 초안의 Edge Case)이 사라진다. (b) variant도 모든 backend 타입의 완전한 정의가 공개 헤더에 있어야 한다. 가상 호출 비용은 경계를 프레임당 몇 번 넘는 정도라 문제가 되지 않는다(Assumption 3). concept은 backend 인터페이스가 아니라 엔진 안의 값 타입(수학, 컴포넌트)에 쓴다 |
| 3 | **backend 경계는 "프레임당 몇 번" 단위로 긋는다**: 창 이벤트 펌프, 스왑, 그리기 명령 묶음 제출. 원소마다(엔티티, 정점, 입력 키 하나) 경계를 넘는 API는 만들지 않는다 | 원소 단위 가상 호출 | 이전 초안이 걱정한 vtable 비용은 원소 단위 경계에서만 의미가 있다. 이 규칙이 Assumption 2의 비용 근거다 |
| 4 | **모든 시스템은 `headless` backend를 하나 갖고, 그것은 "기록하는" backend다** (창 없음, GPU 없음, 결정적 시간). 받은 경계 호출을 한 줄씩 결정적인 텍스트로 남기고(`recorded()`가 줄 목록을 돌려줌, 주소·실제 시각 없음), 입력은 호출자가 넣는다(스크립트로 키·창 이벤트를 주입). 상태(창 크기, 만든 리소스 수)는 실제처럼 유지한다. 단위·시나리오 테스트, CI(090-14, 화면 없는 runner), 텍스트 플레이그라운드 레슨은 이것으로 돈다. 실제 backend(GLFW 등)는 CMake 옵션이 켜질 때만 빌드한다 | (a) 테스트에서만 쓰는 mock을 tests/에 둠; (b) Godot headless처럼 빈 값만 돌려주는 dummy, Unreal NullDrv처럼 아무것도 하지 않는 backend | 플레이그라운드는 지금 텍스트·이벤트만 보여 주고(070-09 전), CI runner에는 디스플레이가 없다. headless가 라이브러리의 정식 backend여야 레슨 코드와 테스트 코드가 같은 경로를 탄다. (b)는 "돌아간다"만 보여 준다. 기록이 있으면 "그리기 명령이 이 순서로 나갔다"를 텍스트로 보고, 레슨 과제의 `expect`와 테스트가 그 줄을 비교할 수 있다. 기록을 Tracer 이벤트로도 낼지는 각 시스템 작업이 정한다. 070-09는 나중에 프레임을 페이지로 보내는 backend를 같은 자리에 더한다 |
| 5 | **외부 라이브러리는 vcpkg manifest(`vcpkg.json`)와 `find_package`로 들인다**, 기능(feature)별로 켠다(`engine-glfw` 등). CMake 옵션 `ATUGCC_ENGINE_<SYSTEM>_BACKENDS`(예: `ATUGCC_ENGINE_WINDOW_BACKENDS=headless;glfw`)이 빌드에 넣을 backend를 고르고, 기본값은 `headless`만 | 이전 초안: `FetchContent` | 저장소는 이미 vcpkg toolchain과 manifest로 의존을 들인다(`CMakeLists.txt` 머리, Boost). 방식을 둘로 나누지 않는다. 기본값이 headless뿐이면 새 의존 없이 지금의 preset·CI·플레이그라운드가 그대로 빌드된다 |
| 6 | **ECS는 backend가 아니라, 엔진이 쓰는 기능 중 하나다.** EnTT를 감쌀지 직접 만들지는 060-05가 그 스펙에서 정한다(사용자 결정 2026-11-19). 이 작업은 ECS에 대해 아무것도 정하지 않는다 | (a) 이 작업에서 직접 구현으로 정함; (b) 이전 초안: `EcsWorld`가 PIMPL로 `entt::registry`를 감쌈 | 감쌀지 말지는 ECS의 API(템플릿 `view<A, B>()`를 PIMPL 뒤에 둘 수 있는지 등)를 설계할 때에야 판단할 수 있다. 그 판단은 그 기능 작업의 몫이다 |
| 7 | **수학도 같다**: GLM을 감쌀지 직접 만들지, 그리고 `libs/`에 둘지 엔진에 둘지는 060-04가 그 스펙에서 정한다(사용자 결정 2026-11-19) | (a) 이 작업에서 `libs/math` 직접 구현으로 정함; (b) 이전 초안: GLM 별칭·래퍼를 `include/atugcc/math/`에 | 기능의 API를 설계할 때 판단한다. [lib_candidates.md](/docs/lib_candidates.md) "정할 것"의 L10 항목은 060-04가 닫는다 |
| 8 | **네이티브 핸들(`HWND`, X11/Wayland)은 이 작업에서 정하지 않는다.** 필요해지는 작업(060-06 Vulkan surface 등)이 정하도록 KI로 남긴다 | 이전 초안: `std::any` 또는 `void*` | `void*`는 Core 규칙이 금지하고, `std::any`는 받는 쪽이 플랫폼 헤더의 타입을 알아야 해서 결국 `<windows.h>`가 공개 경계로 나온다. 지금 쓰는 곳이 없다 |
| 9 | **엔진 오류 타입 `atugcc::engine::EngineError`** (`BackendNotBuilt`, `BackendInitFailed`, `InvalidConfig`, `NotOnMainThread`)와 `Expected<T>` = `std::expected<T, EngineError>`. 실패의 자세한 문구는 core 로그로 남긴다 | `core::CoreError`에 값을 더함 | core는 엔진을 모른다(층 규칙: 반대 방향 의존 금지). `CoreError`에 엔진 값을 넣으면 core가 엔진 개념을 갖게 된다 |
| 10 | **스레드 규칙**: 창·입력·RHI backend는 `create`를 부른 스레드(메인 스레드)에서만 쓴다. 다른 스레드에서 부르면 `NotOnMainThread`를 돌려준다(디버그·릴리스 모두). 여러 스레드 작업은 060-05 ECS와 L03 job system이 정한다 | 이전 초안: "ECS는 EnTT로 쉽게 멀티스레드" | GLFW는 이벤트·창 함수를 메인 스레드에서만 허용한다. 검사를 넣어 두면 UB 대신 오류가 나온다. ECS의 스레드 모델은 ECS 구현 방식(Assumption 6)에 따르므로 이 작업이 정하지 않는다 |
| 11 | **`atugcc_engine`은 STATIC 라이브러리만 만든다.** SHARED 빌드와 backend 동적 로딩(plugin, L11)은 범위 밖 | SHARED 지원과 export 매크로 | backend는 전역 registry 없이 facade의 `create`가 `switch`로 고른다(Assumption 2). 전역 상태가 없으니 이전 초안의 ODR·registry export 걱정이 생기지 않는다. 동적 로딩은 필요해질 때 L11에서 |
| 12 | **이 작업에는 시나리오 테스트가 없다**(작업 공통 원칙의 예외). 사용자 흐름을 가진 첫 시스템이 060-02이고, 060-02가 첫 엔진 시나리오(headless 창 열기 → 몇 프레임 → 닫기)를 더한다. 레슨도 없다: 엔진 레슨은 기능 작업마다 하나씩(060-04부터) | 오류 타입만 도는 형식적 시나리오 | 이 작업이 더하는 공개 API는 오류 타입뿐이라 "한 흐름"이 없다. 형식만 채운 시나리오는 아무것도 지키지 않는다. 사용자 확인 2026-11-19 |
| 13 | **규칙은 한 곳에**: 엔진 backend 규칙의 정본은 [impl.md](/.agent/rules/impl.md) §5다. 030-01(`atugcc::backend`)도 같은 절을 따른다. 이 스펙 §2.4는 그 내용을 정하는 곳이고, 구현 단계에서 §5로 옮겨 적는다 | 엔진 전용 설계 문서를 따로 둠 | 같은 규칙이 두 문서에 있으면 어긋난다. 에이전트는 코드를 쓸 때 impl.md를 읽는다 |
| 14 | **스펙 파일 이름을 `060_01_engine_backends.md`로 바꾼다**(사용자 결정 2026-11-18, legacy 이름 `07_game_engine_adapters.md`). 아직 DONE 전인 초안이라 이 파일을 고쳐 쓴다(§4의 sub-spec 규칙은 완료된 스펙에만). 이 일로 [spec.md](/.agent/rules/spec.md) §5에 "DONE 전인 legacy 스펙은 다음에 고칠 때 `NNN_SS_<slug>.md`로 바꿀 수 있다"는 예외를 더한다. 봉인된 task 기록(090-01, 090-05, 090-07)의 옛 링크는 그대로 두고, 문서 검사가 오류로 보는 스펙 안의 링크(090-05 §8)만 새 경로로 고친다 | legacy 이름 유지 | 파일 이름에 "adapters"가 남으면 용어 규칙(impl.md §5)과 어긋나고, 나중에 파일 목록에서 060-01을 찾기 어렵다 |
| 15 | **backend가 가진 리소스는 handle로 가리킨다** (Godot RID, sokol `sg_buffer`). `Handle<Tag>`는 인덱스 + 세대 번호를 가진 값 타입이고, 태그 타입마다 다른 타입이라(`Handle<Texture>`와 `Handle<Buffer>`가 섞이지 않음) 기본값은 "없음"이다. 지워진 리소스의 handle을 넘기면 UB 대신 오류가 나온다. 리소스를 만드는 시스템(060-06 RHI, 060-07 자원)이 handle을 돌려주고, 사용자는 포인터를 받지 않는다. **이 작업은 규칙만 정한다.** 타입과 저장소는 L02 slot map(`libs/`)이 만들고, 리소스를 처음 돌려주는 시스템(060-06 또는 060-07)보다 먼저 온다 | (a) `std::shared_ptr<Texture>`; (b) facade 객체를 리소스마다 하나씩(PIMPL 객체 수천 개); (c) 이 작업에서 `Handle`을 엔진 헤더로 만듦 | (a) 소유권이 흩어지고 backend가 리소스를 언제 지울지 모른다. (b) 리소스마다 힙 할당과 가상 호출이 생겨 Assumption 3의 경계 규칙과 어긋난다. handle은 정수 하나라 경계를 싸게 넘고, 기록하는 headless(Assumption 4)가 `texture#3`처럼 결정적으로 찍을 수 있다. (c) 세대 번호를 가진 handle은 게임이 아닌 프로그램도 쓰므로 `libs`가 맞는 자리다([lib_candidates.md](/docs/lib_candidates.md) 층 기준). 지금 만들면 L02가 생길 때 옮겨야 한다 |
| 16 | **앱은 시스템을 명시적인 순서로 조립하고, 한 프레임은 이름 붙은 단계 목록이다** (Bevy Plugin·Schedule, Unity PlayerLoop를 줄인 것). 모양: `App`이 더한 순서대로 시스템을 초기화하고 반대 순서로 정리한다. 프레임 단계는 고정 목록 `Startup → (FixedUpdate* → Update → Render)반복 → Shutdown`이고, 사용자는 `addStep(Phase, name, fn)`으로 단계 안에 함수를 끼운다. 같은 단계 안에서는 더한 순서대로 돈다. `FixedUpdate`는 고정 시간 간격(누적기 방식)으로 프레임당 0번 이상 돈다. 실행은 `runFrames(n)`(headless·테스트·레슨, Bevy `run_once`에 해당)과 `run()`(종료 요청까지). `describeSteps()`가 단계와 함수 이름 목록을 결정적인 텍스트로 돌려주어 레슨과 다이어그램이 프레임 구조를 그대로 보여 준다. **이 작업은 모양만 정하고, 구현은 060-02**(창·루프)가 한다 | (a) Bevy처럼 시스템 간 순서 제약(`before`/`after`)과 자동 병렬 스케줄; (b) Unity처럼 객체마다 가상 `Update()`; (c) Unreal Subsystem처럼 등록만 하면 엔진이 자동으로 만들어 주는 서비스 | (a) 순서가 코드에 바로 보이지 않고 이해 비용이 크다. 병렬은 L03 job system이 생긴 뒤에 다시 본다. (b) 호출 순서와 비용이 흩어진다(Unity도 DOTS로 옮겨 감). (c) 누가 언제 만드는지 숨겨진다. "개발자가 완전히 이해한다"는 목표에는 더한 순서가 곧 실행 순서인 편이 맞다 |
| 17 | **시스템 설정은 지정 초기화로 쓰는 aggregate 구조체다** (sokol `*_desc`). `<System>Config`는 생성자 없는 구조체, 모든 멤버에 기본값이 있어 쓰지 않은 멤버는 쓸 만한 값이 된다: `Window::create({.width = 800, .height = 600, .backend = WindowBackend::Headless})`. 값 검사는 `create`가 하고, 틀리면 `InvalidConfig` | 빌더(`WindowBuilder().width(800)...`), 생성자 인자 목록 | C++20 지정 초기화로 이름이 호출 자리에 보이고 순서 실수는 컴파일 오류가 된다. 빌더는 같은 일에 클래스가 하나 더 든다. C++ 진화 표(§3)와 레슨 소재가 된다 |
| 18 | **backend 인터페이스는 작게 유지한다**: 시스템마다 하나, 함수 20개 이하를 목표로 한다. 넘으면 그 작업의 스펙 Assumption에 이유를 적는다 (sokol: gfx backend 하나가 자료구조 7개, 함수 30개) | 크기 제한 없음 | backend 하나를 새로 쓰는 비용이 곧 "교체 가능"의 실제 비용이다. 인터페이스가 작아야 headless와 실제 backend를 함께 유지할 수 있고 개발자가 한 화면에서 읽는다 |

## 1. Objective
Phase 6 엔진(`atugcc::engine`)의 모든 기능 작업(060-02 ~ 060-10)이 따를 모양을 먼저 정한다: 엔진이 어느 층에 있고 무엇에 의존하는지, 외부 라이브러리(GLFW, Vulkan/OpenGL, Steamworks)를 어떤 backend 경계 뒤에 두는지, backend를 어떻게 빌드에 넣고 고르는지, 화면 없는 환경(테스트, CI, 텍스트 플레이그라운드)에서 어떻게 도는지. 그리고 그 규칙이 실제로 빌드되는 빈 엔진 타깃을 만든다.

목표(사용자, 2026-10-29): 모든 엔진 기능은 웹 플레이그라운드에서 레슨으로도 실습할 수 있어야 한다. 엔진의 프레임과 입력을 페이지에 보이는 일은 070-09다. 이 작업은 그 전까지 headless backend로 레슨이 돌 수 있게 하는 자리를 정한다(Assumption 4).

## 2. Requirement Details

### 2.1 Public API Surface
- `include/atugcc/engine/error.hpp`: `enum class EngineError { BackendNotBuilt, BackendInitFailed, InvalidConfig, NotOnMainThread }`, `template <class T> using Expected = std::expected<T, EngineError>`, `using Result = std::expected<void, EngineError>`, `std::string_view toString(EngineError)`.
- `modules/atugcc/engine.cppm`: 모듈 `atugcc.engine`, 위 헤더를 감싸는 wrapper([impl.md](/.agent/rules/impl.md) §2a).
- 공개 헤더는 표준 헤더와 `<atugcc/...>`만 포함한다(§4 Template 행, AC-3).

### 2.2 Internal Implementation
- `src/engine/error.cpp`: `toString`.
- `src/engine/backends/`: 빈 폴더를 만들지 않는다. 첫 backend는 060-02가 더한다(`headless_window.cpp`).
- CMake: `src/engine/CMakeLists.txt`(또는 최상위의 한 블록, 기존 core 구성을 따름)에 `atugcc_engine` STATIC 타깃. `atugcc_core`에 PUBLIC 링크(`atugcc_headers`는 그것을 통해 따라옴), 반대 방향 없음. backend 옵션의 모양(Assumption 5)은 §2.4에 규칙으로만 적고, 실제 `ATUGCC_ENGINE_WINDOW_BACKENDS` 옵션은 060-02가 더한다.
- 쓰지 않는 로컬 빈 폴더 `include/atugcc/adapter/`, `src/adapters/`(git이 추적하지 않음, 2026-03에 생김)는 "adapter" 이름 규칙에 걸리므로 사용자에게 지울지 묻는다. 저장소 변경은 없다.

### 2.3 Platform Specifics
이 작업에는 없다. 규칙: 플랫폼 차이는 backend 파일 안에만 두고(`#ifdef _WIN32`를 흩지 않음, Core), backend가 지원하지 않는 플랫폼에서는 CMake가 그 backend를 켤 수 없게 막는다(설정 단계 오류).

### 2.4 엔진 backend 규칙 (정본: [impl.md](/.agent/rules/impl.md) §5a로 옮김, 아래는 승인 때의 내용)
1. **층**: `core` ← `libs` ← `engine`. 엔진은 `core`와 `libs`를 쓰고, 그 반대는 없다([lib_candidates.md](/docs/lib_candidates.md)).
2. **facade**: 시스템마다 공개 클래스 하나(`Window`, `Renderer`, `Input` …), `include/atugcc/engine/<system>.hpp`. 이동만 되고 복사는 안 된다. `static Expected<Facade> create(const <System>Config&)`. `<System>Config`는 지정 초기화로 쓰는 aggregate, 모든 멤버에 기본값, 틀린 값은 `InvalidConfig`(Assumption 17).
3. **backend 인터페이스**: `src/engine/<system>_backend.hpp`의 순수 추상 클래스. 공개 헤더에 나오지 않는다.
4. **backend 구현**: `src/engine/backends/<name>_<system>.cpp`. 서드파티 헤더는 여기서만 포함한다. C 핸들(`GLFWwindow*` 등)은 사용자 정의 deleter를 가진 `std::unique_ptr`로 든다.
5. **고르기**: `<System>Config::backend`(enum, 모든 값이 항상 선언됨). 빌드에 없는 값을 고르면 `create`가 `BackendNotBuilt`. `availableBackends()`가 빌드에 든 값을 돌려준다.
6. **headless**: 모든 시스템에 있고 항상 빌드된다. 결정적이다(시간은 호출자가 진행, 출력에 주소·실제 시각 없음). 받은 경계 호출을 텍스트 줄로 기록하고(`recorded()`), 입력은 호출자가 주입한다(Assumption 4).
7. **경계 단위**: 프레임당 몇 번(Assumption 3).
8. **스레드**: Assumption 10.
9. **의존 들이기**: vcpkg manifest의 feature + `find_package`, 옵션 `ATUGCC_ENGINE_<SYSTEM>_BACKENDS`, 기본 `headless`.
10. **이름**: "adapter"는 쓰지 않는다(기존 §5).
11. **리소스 handle**: backend가 가진 리소스는 `Handle<Tag>`(인덱스 + 세대, L02 slot map)로 가리키고 포인터를 내주지 않는다. 지워진 리소스의 handle은 오류(Assumption 15).
12. **앱과 단계**: 시스템은 `App`에 더한 순서대로 초기화, 반대 순서로 정리. 단계는 고정: `Startup` 한 번, 프레임마다 `FixedUpdate`(0번 이상) → `Update` → `Render`, `Shutdown` 한 번. 단계 안은 더한 순서. `runFrames(n)`, `run()`, `describeSteps()`(Assumption 16, 구현 060-02).
13. **설정 구조체**: 규칙 2와 Assumption 17.
14. **인터페이스 크기**: backend 인터페이스는 시스템마다 하나, 함수 20개 이하 목표, 넘으면 스펙에 이유(Assumption 18).

## 3. C++ Standard Evolution
| Approach | Standard | Description |
|----------|----------|-------------|
| Legacy | C++11/14/17 | `IWindow` 같은 가상 기반 클래스를 사용자에게 그대로 노출하고 `new GlfwWindow`를 직접 만든다. 실패는 `bool init()`이나 예외. 공개 헤더가 backend 헤더를 포함하는 일이 흔하다 |
| Modern | C++20 | 공개 facade + PIMPL로 backend 타입을 숨기고, backend 인터페이스는 구현 파일 안에만 둔다. 엔진 안의 값 타입(수학, 컴포넌트)에는 concept을 쓴다. 설정은 지정 초기화(`{.width = 800}`)로 쓰는 aggregate. 모듈 `atugcc.engine`으로 공개 이름을 내보낸다 |
| Latest | C++23 | `create`가 `std::expected<Facade, EngineError>`를 돌려주어 backend 초기화 실패를 예외 없이 알린다. 이벤트 콜백(060-02, 060-03)은 `std::move_only_function` |

evolution 페이지는 새로 쓰지 않는다. PIMPL과 `expected`는 [09_error_expected](/docs/specs/09_error_expected.md)와 기존 페이지가 다룬다. 엔진 레슨이 생길 때 필요한 페이지를 그 작업이 정한다.

## 4. Edge Cases
- [x] Thread safety / memory ordering: 창·입력·RHI는 메인 스레드 전용, 어기면 `NotOnMainThread`(Assumption 10). 이 작업의 코드(`toString`)는 상태가 없다.
- [x] Resource lifetime / RAII: facade가 `unique_ptr<Impl>`로 backend를 소유, C 핸들은 deleter 있는 `unique_ptr`(§2.4-4). 이동된 facade는 비어 있고, 비어 있는 facade의 메서드는 060-02가 정한다(그 작업의 Edge Case).
- [x] Platform differences: backend 파일 안에만, 지원하지 않는 플랫폼은 CMake가 막는다(§2.3).
- [x] Template instantiation / compile time: 공개 헤더는 표준·atugcc 헤더만 포함(AC-3). backend 타입은 템플릿 인자로 나오지 않는다(Assumption 2).
- [x] ODR: 전역 registry 없음, STATIC만(Assumption 11). `toString`은 `.cpp`에 정의.
- [x] Undefined behaviour: `EngineError` 범위 밖 값의 `toString`은 `"unknown"`(캐스트로 만든 값). `void*` 없음(Assumption 8).

## 5. Acceptance Criteria
| ID | Criterion | Verified by |
|---|---|---|
| AC-1 | `atugcc_engine` 타깃이 `windows-x64-debug`, `linux-x64-debug`에서 경고 없이 빌드되고, 새 vcpkg 의존이 없다(`vcpkg.json` 변경 없음) | `py -3 .agent/scripts/build.py --preset <p> --test` 두 preset, 빌드 로그, `git diff main -- vcpkg.json` 비어 있음 |
| AC-2 | `EngineError`의 모든 값이 서로 다른, 비지 않은 `toString`을 가지며 범위 밖 값은 `"unknown"`; `Expected<int>`가 값과 오류를 담는다 | 단위 테스트 `EngineError.*` (label `unit`) |
| AC-3 | `include/atugcc/engine/`의 모든 헤더가 표준 헤더와 `<atugcc/...>`만 포함한다 | 단위 테스트 `EngineHeaders.OnlyStdAndAtugccIncludes`: 소스 트리의 헤더를 읽어 `#include`를 검사(새 헤더가 생겨도 자동으로 덮음) |
| AC-4 | `import atugcc.engine;`만으로 `EngineError`, `Expected`, `toString`을 쓸 수 있다 | 단위 테스트 하나가 헤더 없이 모듈만 import해서 빌드·통과 |
| AC-5 | `core`·`libs`의 어떤 타깃도 `atugcc_engine`에 링크하지 않는다 | lead 리뷰: `grep -rn atugcc_engine CMakeLists.txt libs src` 결과가 엔진 자신과 tests뿐 |
| AC-6 | impl.md §5에 §2.4의 규칙 14개가 있고, todo·lib_candidates가 Assumption 6·7·15·16을 반영한다 | 문서 diff 리뷰 + `py -3 .agent/scripts/lint_docs.py` exit 0 |

## 6. Out of Scope
- 창·메인 루프, `App`과 프레임 단계(Assumption 16), 첫 실제 backend(GLFW), 첫 기록하는 headless backend, 첫 엔진 시나리오 테스트 — 060-02
- `Handle<Tag>`와 slot map — L02(`libs/`, 060-06·060-07보다 먼저, Assumption 15)
- 수학: 감쌀지 직접 만들지, 둘 곳 — 060-04 (Assumption 7)
- ECS: EnTT를 감쌀지 직접 만들지 — 060-05 (Assumption 6)
- RHI, 그리고 네이티브 핸들을 어떻게 내보낼지 — 060-06, 새 KI (Assumption 8)
- SHARED 빌드, backend 동적 로딩 — L11 plugin 후보 (Assumption 11)
- 플레이그라운드 페이지에 프레임·입력 보이기 — 070-09
- `atugcc::backend`(DB 등) 인터페이스 — 030-01, 같은 impl.md §5를 따른다

## 7. Dependencies & Backends
이 작업은 외부 라이브러리를 더하지 않는다. 앞으로의 후보(각 작업이 vcpkg feature로 더함): 창·입력 GLFW 또는 SDL3(060-02에서 고름), 그래픽스 OpenGL(GLAD)/Vulkan(060-06), Steamworks(060-10). ECS(EnTT 여부)와 수학(GLM 여부)은 각 기능 작업이 정한다(Assumption 6, 7).

## 8. Documentation Updates
| Document | Section | Change |
|---|---|---|
| [impl.md](/.agent/rules/impl.md) | §5 | §2.4의 엔진 backend 규칙 14개. 030-01도 같은 절을 따른다는 한 줄 |
| [agent_todo.md](/docs/agent_todo.md) | Phase 6, 진행 순서 B | 060-01 노트 갱신; 060-04 노트 "GLM 여부와 둘 곳을 이 작업이 정함"; 060-05 노트 "EnTT 여부를 이 작업이 정함"; 060-02 노트 "`App`·프레임 단계, 첫 backend, 기록하는 headless, 첫 엔진 시나리오"; 엔진 줄 순서에 "L02 slot map은 060-06 전" |
| [lib_candidates.md](/docs/lib_candidates.md) | L02·L10 행, "정할 것" | L02 관련 칸에 "060-06·060-07 리소스 handle"; "정할 것"의 L10 항목에 "060-04가 정함(060-01 Assumption 7)" |
| [known_issues.md](/docs/known_issues.md) | 새 KI | 네이티브 핸들 노출 방식(060-06에서 정함) |
| 모듈 목록이 있는 README | 모듈 표 | `atugcc.engine` 한 줄 (구현 때 해당 README를 찾아 고침) |

## 9. Technical Constraints
- Compiler: MSVC (VS 2026) / Clang 20 with libstdc++ 14 (Linux)
- CMake: 4.0+ (C++20 modules always on)
- C++ Standard: C++23 (C++20 minimum)

## 10. Context & References
- [lib_candidates.md](/docs/lib_candidates.md) — 층 나누기, L01·L02·L10·L11
- [impl.md](/.agent/rules/impl.md) §2a 모듈, §5 backend
- [core error.hpp](/include/atugcc/core/error.hpp) — 같은 모양의 `Expected` 별칭
- [core.cppm](/modules/atugcc/core.cppm) — 모듈 wrapper의 본보기
- [090-14 CI](/docs/specs/090_14_ci.md) — 화면 없는 runner
- [web/README.md](/web/README.md) — 플레이그라운드가 레슨을 빌드·실행하는 방식(`linux-x64-playground`)

## 11. Implementation Plan
- [ ] Step 1: `include/atugcc/engine/error.hpp`, `src/engine/error.cpp`, `atugcc_engine` STATIC 타깃.
- [ ] Step 2: `modules/atugcc/engine.cppm` wrapper, 타깃의 `CXX_MODULES` file set.
- [ ] Step 3: 단위 테스트 `EngineError.*`, `EngineHeaders.OnlyStdAndAtugccIncludes`, 모듈 import 테스트(tests/CMakeLists.txt에 등록, label `unit`).
- [ ] Step 4: 문서(§8). impl.md §5에 규칙을 옮긴 뒤 이 스펙 §2.4는 "impl.md §5로 옮김" 한 줄을 남김.

## 12. Verification Plan
- [ ] Build, zero warnings: `py -3 .agent/scripts/build.py --preset windows-x64-debug --test`, `py -3 .agent/scripts/build.py --preset linux-x64-debug --test`
- [ ] Unit 테스트: `--label unit`
- [ ] Scenarios: 없음(Assumption 12)
- [ ] 문서 gate: `py -3 .agent/scripts/lint_docs.py` exit 0
- [ ] Every AC row has its evidence in `testrecord.md` (evidence runs with `--report`, [test.md](/.agent/rules/test.md) §6)

## History / Amendments
- 2026-10-29 (090-05): terms changed from "adapter" to "pluggable backend" (user: "adapter" is kept for the GoF pattern; the point is loose coupling and flexibility). Objective gains the playground goal (070-09). The file keeps its legacy name (spec.md §5). Still a draft: review the whole spec before the task starts (the build and test steps predate `CMakePresets.json` and `build.py`).
- 2026-11-18: 전체 재검토, 템플릿 형식으로 다시 씀. 범위를 구조·뼈대로 줄임(GLFW·EnTT·GLM 구현은 060-02/05/04로), `FetchContent` → vcpkg, 템플릿/variant 대신 facade + PIMPL + 내부 추상 인터페이스, headless backend 필수, ECS·수학은 직접(제안, 2026-11-19에 각 기능 작업으로 넘김), `void*`/`std::any` 네이티브 핸들 제거, 빌드·테스트 명령을 `build.py` preset으로. 승인 대기.
- 2026-11-18: 엔진 비교(Unreal, Godot, Bevy, Unity, sokol, The Machinery) 뒤 사용자 요청으로 네 가지를 더함: 리소스 handle(Assumption 15, Godot RID·sokol), 기록하는 headless(Assumption 4 고침, NullDrv·Godot headless를 발전), 앱 조립과 프레임 단계(Assumption 16, Bevy·PlayerLoop), 지정 초기화 설정과 작은 backend 인터페이스(Assumption 17·18, sokol). `EngineError`에 `InvalidConfig`. 규칙 10개 → 14개. 승인 대기.
- 2026-11-19 (구현 중, 문서 리뷰): §2.4 규칙 12의 문구를 Assumption 16과 같게 고침(`Startup`·`Shutdown`은 한 번, 프레임마다 `FixedUpdate` 0번 이상 → `Update` → `Render`). 뜻은 바뀌지 않음. 규칙 정본은 impl.md §5a.
- 2026-11-19: 사용자 결정으로 Assumption 6·7을 각 기능 작업(060-05, 060-04)에 넘기고 Assumption 12(시나리오 없음)를 확인. 승인 2026-11-19.
- 2026-11-18: 파일 이름 `07_game_engine_adapters.md` → `060_01_engine_backends.md` (사용자 결정, Assumption 14).
- 2026-11-19: [060-01-01](/docs/specs/060_01_01_system_contracts.md): 기록을 구조체(`RecordedCall`, `Recorder`)로, 로그·시스템 사이 의존·적합성 테스트·오류 값·모듈 테스트 규칙(impl.md §5a 규칙 15–19), 엔진은 Tracer를 쓰지 않음(Assumption 4의 "Tracer 이벤트로도 낼지"는 060-01-01 Assumption 2로 대체).
