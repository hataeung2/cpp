# Walkthrough 040-03: main.cpp를 예제 콘솔로, adefine.hpp 제거, 엔진 CMakeLists 분리

- Spec: [040_03_sample_console.md](/docs/specs/040_03_sample_console.md), plan: [plan.md](plan.md), tests: [testrecord.md](testrecord.md)
- Branch: `feature/040-03-sample-console`

## Result
- `atugcc_sample`은 이름으로 고르는 데모 콘솔이다. 인자가 없으면 데모 표를 출력하고, `atugcc_sample <name> [args...]`는 데모 하나를, `all`은 `safe` 데모 전부를 실행한다. 모르는 이름은 exit 2. 데모는 `log`, `dump`, `factory`, `decorator`, `command`, `injection`, `iterator`, `cond-var`, `double-dispatch`, `libs`, 그리고 PQXX를 켰을 때 `postgres`. 데모를 더하려면 `kDemos`에 한 줄, `int demoXxx(Args)` 함수 하나를 쓴다(README Workflow 표).
- dump 옵션은 `dump` 데모의 인자가 되었다(`atugcc_sample dump --prepare-dump <p> --trigger-segfault`).
- `include/atugcc/core/adefine.hpp`를 지웠다. `main.cpp`는 `alog::MemoryDump md;`를 직접 쓴다.
- `atugcc_engine`은 `src/engine/CMakeLists.txt`에 있다. install 결과는 전과 같다.
- CTest `sample.list`, `sample.all`, `sample.unknown`(label `sample`)이 콘솔을 지킨다.
- spec과 달라진 점(spec History): `hardware` 데모는 빠졌다(KI-063). `sample.unknown`은 `WILL_FAIL` 대신 출력 문구로 확인한다. `sample/cond_var.hpp`의 data race를 고쳤다(TSan으로 발견, 사용자 결정).
- 070-04와 KI-023 문구가 바뀌었다: `main.cpp`는 레슨으로 비울 대상이 아니라 계속 쓰는 콘솔이다.

두 컴파일러 전체 suite 77/77, 경고 0. ASan·TSan은 `--label sample` 통과(testrecord R6–R13).

## Follow-ups
- KI-063: `sample/general_structure/hardware_interfacing_system.hpp`는 컴파일되지 않는다. 데모로 고칠지 지울지는 사용자가 정한다.

## Lead fallback units
없음. U1, U3, U5는 `lead (small)`, U2는 agy flash가 썼고 lead가 작게 고쳤다(plan 표).
