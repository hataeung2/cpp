# Plan 040-03: main.cpp를 예제 콘솔로, adefine.hpp 제거, 엔진 CMakeLists 분리

- Spec: [040_03_sample_console.md](/docs/specs/040_03_sample_console.md) (approved 2026-11-23)
- Branch: `feature/040-03-sample-console`

## Files
- [DELETE] `include/atugcc/core/adefine.hpp` (§0-6)
- [MODIFY] `sample/double_dispatch.hpp` — `adefine.hpp` include 줄 삭제 (§0-6)
- [MODIFY] `main.cpp` — 데모 표, 데모 함수, `main()` (§0-1..4, 7, 10)
- [NEW] `src/engine/CMakeLists.txt`; [MODIFY] `CMakeLists.txt` — 엔진 블록 이동, `sample.*` 스모크 테스트 (§0-5, 8)
- [MODIFY] `sample/cond_var.hpp` — push를 `door_` 아래로 (TSan race, 사용자 결정, spec History)
- [MODIFY] `README.md`, `tests/README.md`, `docs/agent_todo.md`(070-04), `docs/known_issues.md`(KI-023), `.vscode/launch.json` (§8)

## Design decisions
- D1. `main.cpp` 순서: include → 익명 네임스페이스 안에 `using Args = std::span<const std::string_view>;`, 데모 함수(core → patterns → samples), `struct Demo { std::string_view name; std::string_view summary; int (*run)(Args); bool safe; }`(`safe`: `all`에 들어감), `constexpr Demo kDemos[] = {...}` → `main()`. 표가 함수 뒤에 있어 선언을 따로 두지 않는다.
- D2. `main()`: `std::cout << "hi"` 지움. `alog::MemoryDump md;`(크래시 핸들러) → `std::vector<std::string_view> args(argv + 1, argv + argc)` → 인자 없음: 표 출력(`stdout`), 0 → `all`: `safe`인 데모를 표 순서로 `---- <name> ----` 머리줄과 함께 빈 `Args`로 실행, 처음 0이 아닌 값을 반환 → 이름이 맞으면 `run(Args{args}.subspan(1))` → 없으면 `stderr`에 "unknown demo" + 표, 2.
- D3. `log [threads msgs]`: argv 기록(`DbgBuf::log`, Debug), 스레드 둘 × 125줄(지금 t1/t2), 스레드 3 한 줄. 인자 둘이 있으면 그 앞에 stress(지금 코드). 숫자 파싱은 `std::from_chars`; 잘못된 값이면 `stderr` 안내, 2. 스레드는 모두 데모 안에서 join.
- D4. `dump [--prepare-dump <path>] [--dump-now] [--trigger-segfault]`: 플래그가 없으면 `--dump-now`와 같다(`all`이 쓰는 안전한 기본). 순서: prepare(지금 `#ifdef _WIN32` 두 갈래 그대로) → trigger-segfault(지금 코드, 두 플랫폼 null 쓰기를 한 갈래로: `#else` 분기 없이) → dump-now(지금 코드). 모르는 플래그: 2.
- D5. `libs`: 040-01의 주석 예시(`sample::Rectangle r(1, 2)`, `sample::Sound s(10)`)를 실행. `postgres`: `#ifdef ATUGCC_ENABLE_PQXX`로 함수와 표 줄을 함께, `postgreConnectionTest()`를 try/catch(`std::exception`)로 감싸 실패면 1, `safe = false`.
- D6. 패턴 데모(`factory`, `decorator`, `command`, `injection`, `iterator`)와 `cond-var`, `double-dispatch`(지금 주석 코드: `SystemA<std::string>`/`SystemB<std::string>` 주고받기), `hardware`(`gs::hardwareInterfacingSample()`, `sample/general_structure/hardware_interfacing_system.hpp`)는 각 sample 함수를 부르고 0. 인자는 받지 않는다(`Args` 무시: `[[maybe_unused]]`가 아니라 이름 없는 매개변수).
- D7. 죽은 주석 호출(`astate::stateChangeSample()`, `observer::observerSample()`)과 주석 블록은 남기지 않는다(Core: commented-out code). `using namespace std;` 지움(§0-7). 레거시 패턴 헤더 안의 `using namespace std;`는 KI-023 몫으로 그대로.
- D8. CMake: `src/engine/CMakeLists.txt`는 루트 블록(주석 포함)을 그대로, 경로는 `CMAKE_CURRENT_SOURCE_DIR` 기준 상대(`error.cpp`), 모듈은 `${PROJECT_SOURCE_DIR}/modules`. 루트 자리에 주석 한 줄 + `add_subdirectory(src/engine)`(core 바로 뒤, 같은 위치). 스모크 테스트는 루트 Tests 블록 안 `if (TARGET atugcc_sample)`: `sample.list`(인자 없음), `sample.all`(`all`), `sample.unknown`(`no-such-demo`, `WILL_FAIL TRUE`), 모두 `LABELS sample`, `WORKING_DIRECTORY ${CMAKE_BINARY_DIR}`(`log/`가 빌드 폴더에 생김), TSan이면 `ENVIRONMENT ${ATUGCC_TSAN_ENVIRONMENT}`와 launcher(`tests/`와 같게).

## Units
| Unit | File | Change (what, where, AC) | Check | Risky | Author | Reviewer | Tokens (in / out) | Status |
|---|---|---|---|---|---|---|---|---|
| U1 | `include/atugcc/core/adefine.hpp`, `sample/double_dispatch.hpp` | 삭제, include 줄 삭제 (AC-1) | `git grep -c adefine -- ':!docs'` = `main.cpp`만(U2가 지움) | no | lead (small) | cpp-reviewer (U4와 함께 AC-1 grep 확인) | — | done |
| U2 | `main.cpp` | D1–D7 (AC-1..4) | build `atugcc_sample` windows; `atugcc_sample`, `all`, `no-such-demo` exit 0/0/2; `grep -c "using namespace\|REGISTER_MEMORY"` = 0 | yes (스레드 수명, `span` 수명, 플랫폼 분기, 크래시 경로) | agy flash; lead (small): `hardware` 데모 뺌(KI-063, 컴파일 안 됨), 표 출력을 `std::format`으로 | codex luna (high): 1건(Clang `-Wnull-dereference` 추정) → Linux 빌드 경고 0으로 해당 없음 | flash 78k / 25k; luna 161k / 2k | done |
| U3 | `CMakeLists.txt`, `src/engine/CMakeLists.txt` | D8 (AC-2, AC-3, AC-5) | `--label sample` 두 preset; 전체 빌드; install | yes (두 파일이 함께, install export) | lead (small); `sample.unknown`은 `WILL_FAIL` 대신 출력 문구(spec History) | codex luna (medium): none | luna 76k / 1k | done |
| U4 | `README.md`, `tests/README.md`, `docs/agent_todo.md`, `docs/known_issues.md`, `.vscode/launch.json` | §8, KI-063 | `lint_docs.py` exit 0 | no | lead | cpp-reviewer: 3건(KI-063 줄 번호·범위 표현 2, README "`safe` demo") → 고침 | 37k (합계) | done |
| U5 | `sample/cond_var.hpp` | push 다섯 줄을 `std::lock_guard lock(door_)` 블록으로 (TSan race; spec History) | `linux-x64-tsan --label sample` 3/3 | yes (lock) | lead (small) | codex luna (high): none | luna 52k / 1k | done |
