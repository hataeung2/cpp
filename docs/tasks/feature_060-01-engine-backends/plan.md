# Plan 060-01: 엔진 backend 구조 — 층, backend 규칙, 엔진 타깃 뼈대

- Spec: [060_01_engine_backends.md](/docs/specs/060_01_engine_backends.md) (approved 2026-11-19)
- Branch: `feature/060-01-engine-backends`

## Files
- [NEW] `include/atugcc/engine/error.hpp` — `EngineError`, `Expected<T>`, `Result`, `toString` 선언 (§2.1)
- [NEW] `src/engine/error.cpp` — `toString` 정의 (§2.2)
- [NEW] `modules/atugcc/engine.cppm` — 모듈 `atugcc.engine` wrapper (§2.1, impl.md §2a)
- [MODIFY] `CMakeLists.txt` — `atugcc_engine` STATIC 타깃(core 블록 뒤, 같은 모양), `CXX_MODULES` file set, install 목록
- [NEW] `tests/engine/test_engine_error.cpp` — AC-2
- [NEW] `tests/engine/test_engine_headers.cpp` — AC-3
- [NEW] `tests/modules/test_engine_module.cpp` — AC-4
- [MODIFY] `tests/CMakeLists.txt` — 세 파일 등록, `atugcc_engine` 링크, `ATUGCC_SOURCE_DIR` 정의(AC-3이 소스 트리의 헤더를 읽음)
- [MODIFY] 문서: `.agent/rules/impl.md` §5, `docs/agent_todo.md`, `docs/lib_candidates.md`, `docs/known_issues.md`(새 KI), 모듈 표가 있는 README

## Design decisions (spec에 없던 세부)
- D1. CMake는 core와 같이 최상위 `CMakeLists.txt`의 한 블록으로 둔다(spec §2.2 "기존 core 구성을 따름"). `src/engine/CMakeLists.txt`는 만들지 않는다: core가 그렇게 하지 않고, 파일 하나짜리 타깃이다.
- D2. `toString`은 `[[nodiscard]] std::string_view toString(EngineError) noexcept;`, `.cpp`에서 `switch`. 범위 밖 값은 `"unknown"`, 각 값은 열거자 이름 그대로(`"BackendNotBuilt"` …). core `to_string`의 이름은 바꾸지 않는다(이 작업 범위 밖).
- D3. `atugcc_engine`은 `atugcc_core`에 PUBLIC 링크한다(spec 층 규칙: engine → core). 지금 쓰는 core 기능은 없지만, 실패 문구를 core 로그로 남기는 규칙(Assumption 9)을 060-02가 바로 쓴다. `atugcc_headers`는 `atugcc_core`를 통해 따라온다.
- D4. AC-3 검사: 테스트 파일 안의 `isAllowedInclude(std::string_view target)` 판정 함수 — `<name>`은 name이 C++23 표준 헤더 목록(`kStandardHeaders`, C `.h` 형식 제외)에 있거나 `atugcc/`로 시작하고 `..`이 없을 때 허용. `"..."` 형식은 `atugcc/`로 시작하고 `..`이 없을 때만 허용. 그 밖은 거부. 테스트는 (a) 판정 함수를 거부 예(`<GLFW/glfw3.h>`, `<windows.h>`, `"vulkan/vulkan.h"`, `<entt/entt.hpp>`, `<QWidget>`, `<atugcc/../GLFW/glfw3.h>`, `<stdio.h>`)와 허용 예(`<expected>`, `<atugcc/core/error.hpp>`)로 검사하고, (b) `ATUGCC_SOURCE_DIR/include/atugcc/engine/`의 모든 파일(확장자 무관)을 읽어 판정한다. 헤더가 0개면 실패, 읽지 못한 파일도 실패(검사가 헛돌지 않게). U3 리뷰(cpp-reviewer) 뒤 lead가 고친 판(처음 판은 "`/`와 `.`이 없으면 표준", `.hpp`만).

## Units
| Unit | File | Change (what, where, AC) | Check | Risky | Author | Reviewer | Tokens (in / out) | Status |
|---|---|---|---|---|---|---|---|---|
| U1 | `include/atugcc/engine/error.hpp`, `src/engine/error.cpp` | 새 공개 헤더와 `toString` 정의 (§2.1, D2; AC-2) | `grep -c` 열거자: 헤더 4, cpp 8(case·문자열); build `atugcc_engine` | yes (새 공개 헤더) | agy flash | codex luna: none | 60k / 7k (luna 40k / 0.1k) | done |
| U2 | `CMakeLists.txt`, `modules/atugcc/engine.cppm` | `atugcc_engine` 타깃, 모듈 wrapper, install (§2.1, §2.2, D1, D3; AC-1, AC-4, AC-5) | `build.py --preset windows-x64-debug --target atugcc_engine` 경고 없음 | no | lead (small) | cpp-reviewer: none (스펙 §2.2 문구를 D3에 맞춤) | — | done |
| U3 | `tests/engine/*.cpp`, `tests/modules/test_engine_module.cpp`, `tests/CMakeLists.txt` | AC-2, AC-3(D4), AC-4 테스트 | `--gtest-filter Engine*` 6 통과; 변이 검사(`<GLFW/glfw3.h>` 헤더 추가 → 실패) | no | agy flash; review fixes lead (small) | cpp-reviewer: 6건 → 1–4 lead 수정, 재리뷰 none(D4 문구 고침); 5·6 수용 | 99k / 18k | done |
| U4 | `.agent/rules/impl.md` | §5a에 spec §2.4 규칙 14개, 030-01도 따른다는 줄 (AC-6) | `lint_docs.py` exit 0 | no | lead | cpp-reviewer: 2건(규칙 12 문구, 030-01 범위) → 고침, 재리뷰 none | — | done |
| U5 | `docs/agent_todo.md`, `docs/lib_candidates.md`, `docs/known_issues.md`, `README.md` | spec §8의 나머지 (AC-6), KI-059 | `lint_docs.py` exit 0 | no | lead | cpp-reviewer: none (U4와 같은 호출) | — | done |

## C++20/23 features
`std::expected`(C++23) 별칭, 모듈 wrapper(C++20). 새 evolution 페이지 없음(spec §3).
