# Plan 010-11: core 실수 방지 도구 — PassKey, ScopeExit, 컴파일 실패 검사

- Spec: [010_11_mistake_proof_tools.md](/docs/specs/010_11_mistake_proof_tools.md) (approved 2026-11-19)
- Branch: `feature/010-11-mistake-proof-tools`

## Files
- [NEW] `include/atugcc/core/pass_key.hpp`, `include/atugcc/core/scope_exit.hpp` (§2.1)
- [MODIFY] `modules/atugcc/core.cppm` — export 둘
- [NEW] `tests/core/test_pass_key.cpp`, `tests/core/test_scope_exit.cpp`; [MODIFY] `tests/modules/test_core_module.cpp` (AC-6)
- [NEW] `tests/compile_fail/pass_key_outsider.cpp`, `pass_key_bit_cast.cpp`, `scope_exit_throwing.cpp`
- [MODIFY] `tests/CMakeLists.txt` — 새 테스트 소스, `atugcc_compile_fail(name regex)`, 세 검사
- [MODIFY] `tests/README.md`, `.agent/rules/test.md` §2, `README.md` (§8)

## Design decisions
- D1. `PassKey<Owner>`의 private 기본 생성자는 spec대로 `PassKey() = default;`. C++20부터 생성자를 선언한 클래스는 aggregate가 아니므로 `{}`는 값 초기화로 private 생성자를 거치고, 접근 검사는 부르는 쪽(Owner의 멤버인지)에서 일어난다. 복사·이동은 삭제(spec Assumption 2). **구현 중 바꿈**: 소멸자를 사용자 정의(`~PassKey() {}`)로. Clang 20은 복사·이동만 삭제한 클래스를 trivially copyable로 보아 `bit_cast` 위조가 컴파일됐다(U3가 찾음, spec History).
- D2. `ScopeExit`의 제약은 `requires std::is_nothrow_invocable_v<F&>`, 멤버 `F f_; bool active_ = true;`, 소멸자 `~ScopeExit() { if (active_) f_(); }`(암시적 `noexcept`). 생성자는 `explicit ScopeExit(F f) noexcept(std::is_nothrow_move_constructible_v<F>) : f_(std::move(f)) {}`.
- D3. 컴파일 실패 검사: `atugcc_compile_fail(name regex)`가 `add_executable(compile_fail_<name> EXCLUDE_FROM_ALL tests/compile_fail/<name>.cpp)`(링크 `atugcc_headers`: 두 도구는 header-only이고, 경고·`-Werror` 옵션이 함께 따라온다)와 `add_test(NAME compile_fail.<name> COMMAND ${CMAKE_COMMAND} -D... -P tests/compile_fail/run_compile_fail.cmake)`(구현 중 바꿈, U3 리뷰 뒤: 스크립트가 원본 시각을 갱신하고 빌드한 뒤 ① 빌드 실패 ② 출력이 `<regex>`와 맞음 ③ 그 파일의 모든 오류가 FORBIDDEN 줄에 있음을 스스로 판정해 `COMPILE_FAIL_OK`를 찍는다), `PASS_REGULAR_EXPRESSION COMPILE_FAIL_OK`, `RESOURCE_LOCK atugcc_build_dir`, label `unit`, `ENVIRONMENT_MODIFICATION`은 없음. 빌드 명령은 multi-config 생성기면 `--config $<CONFIG>`를 붙인다(Ninja 단일 설정이면 무해).
- D4. 각 실패 파일은 머리 주석에 "무엇이 컴파일되면 안 되는가"와 그 판(금지된 줄 하나)을 표시하는 `// FORBIDDEN:` 줄 하나. AC-5 변이는 그 줄만 지운다.
- D5. 정규식은 두 preset에서 실제 문구를 보고 정한다(U3). 후보: Owner가 아닌 호출 — MSVC `C2248`, Clang `is a private member|calling a private constructor`; bit_cast — MSVC `C2672|C7500|bit_cast`, Clang `no matching function for call to 'bit_cast'`; 던지는 람다 — MSVC `C7500|constraints not satisfied|C2672`, Clang `constraints not satisfied|is_nothrow_invocable`.

## Units
| Unit | File | Change (what, where, AC) | Check | Risky | Author | Reviewer | Tokens (in / out) | Status |
|---|---|---|---|---|---|---|---|---|
| U1 | `include/atugcc/core/pass_key.hpp`, `include/atugcc/core/scope_exit.hpp`, `modules/atugcc/core.cppm` | 새 공개 헤더 둘과 export (§2.1, D1, D2) | `grep -c` export 2; build `atugcc_core` | yes (새 공개 헤더, 템플릿) | agy flash; review fix lead (small): `~PassKey() {}` (U3가 Clang의 bit_cast 위조를 찾음) | codex luna: none; 수정 재리뷰 none | 54k / 10k (luna 92k / 3k, 재리뷰 163k / 4k) | done |
| U2 | `tests/core/test_pass_key.cpp`, `tests/core/test_scope_exit.cpp`, `tests/modules/test_core_module.cpp`, `tests/CMakeLists.txt` | AC-2, AC-4, AC-6 | `--gtest-filter` 14 통과(두 preset) | no | agy flash; review fix lead (small) | cpp-reviewer: 1건(실패할 수 없는 `static_assert`) → 지움 | 92k / 17k | done |
| U3 | `tests/compile_fail/*.cpp`, `tests/compile_fail/run_compile_fail.cmake`, `tests/CMakeLists.txt` | AC-3, AC-5 (D3–D5) | 두 preset에서 `compile_fail.*` 통과; 변이 A·B 두 preset | no | lead (small) | cpp-reviewer: 6건 → 모두 고침(스스로 판정하는 스크립트, `RESOURCE_LOCK`, 쓰지 않는 코드, plan 문구); 재리뷰 3건(헤더 안 오류, MSVC 열 형식, 낡은 주석) → 모두 고침 | — | done |
| U4 | `tests/README.md`, `.agent/rules/test.md`, `README.md` | §8 | `lint_docs.py` exit 0 | no | lead | cpp-reviewer: 1건("다른 이유로 실패하면 통과 안 함"이 정규식만으로는 거짓) → 판정 방식과 문서를 함께 고침 | — | done |
