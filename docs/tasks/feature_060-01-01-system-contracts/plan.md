# Plan 060-01-01: 엔진 시스템 공통 계약 — 기록, 로그, 시스템 사이 의존, backend 적합성 테스트

- Spec: [060_01_01_system_contracts.md](/docs/specs/060_01_01_system_contracts.md) (approved 2026-11-19)
- Branch: `feature/060-01-01-system-contracts`

## Files
- [NEW] `include/atugcc/engine/recording.hpp` (§2.1), `src/engine/backend_access.hpp`, `src/engine/recording.cpp` (§2.2)
- [MODIFY] `CMakeLists.txt` — `atugcc_engine` 소스, 내부 헤더를 찾을 `src/` include 경로(PRIVATE)
- [MODIFY] `modules/atugcc/engine.cppm` — export 셋
- [NEW] `tests/engine/test_recording.cpp` (AC-2, AC-3, AC-7); [MODIFY] `tests/modules/test_engine_module.cpp` (AC-4)
- [NEW] `tests/compile_fail/recorder_add_outside.cpp`; [MODIFY] `tests/CMakeLists.txt` — 테스트 소스, `src/` include 경로, `atugcc_compile_fail`에 링크할 라이브러리(AC-8)
- [MODIFY] `.agent/rules/impl.md` §5a, `docs/specs/060_01_engine_backends.md` History, `docs/agent_todo.md` 060-02 노트, 새 KI-062(DEFERRED, `atugcc_engine_trace`; `archive_docs.py`가 `docs/known_issues_deferred.md`로 옮김) (§8, Out of Scope)

## Design decisions
- D1. 공개 헤더는 `namespace atugcc::engine::detail { struct BackendAccess; }`를 선언만 한다. `core::PassKey<detail::BackendAccess>`의 `friend Owner;`는 불완전 타입이어도 된다. 정의는 `src/engine/backend_access.hpp`: `static void record(Recorder& recorder, RecordedCall call) { recorder.add({}, std::move(call)); }`(inline). backend와 엔진 단위 테스트가 이것만 쓴다.
- D2. `add`의 리스너 처리(spec Assumption 10): ① `calls_.push_back(std::move(call))`; ② 리스너가 비었으면 끝; ③ 사본 `RecordedCall copy = calls_.back()`; ④ `Listener running; running.swap(listener_);`로 꺼내 들고 `replaced_ = false`; ⑤ `core::ScopeExit restore{[this, &running]() noexcept { if (!replaced_) { listener_.swap(running); } replaced_ = false; }}`; ⑥ `running(copy)`. `setListener`는 `listener_ = std::move(listener); replaced_ = true;`. 바깥(리스너 밖)에서 부른 `setListener`가 `replaced_`를 남기지 않도록, ⑤가 언제나 `false`로 되돌리고 `add`는 ④에서 `false`로 시작한다. `swap`은 `noexcept`라 ScopeExit 제약(`is_nothrow_invocable`)을 지킨다. 리스너가 리스너 안에서 `add`를 부를 길은 없다(PassKey) — 다만 엔진 내부 코드(`BackendAccess`)가 리스너 안에서 기록하면 그때는 리스너가 비어 있으므로 재귀 없이 목록에만 남는다.
- D3. 스레드 제약(spec Assumption 8)은 단계 4: 헤더 주석에 `CONTRACT:` 이유(메인 스레드 전용 시스템만 기록하므로 잠금은 틀린 신호). `calls()` 참조의 유효 기간도 같은 형식(사본으로 돌려주면 매번 복사: 프레임당 읽는 레슨·테스트에 비용, 단계 2는 `lines()`가 이미 값으로 줌).
- D4. 컴파일 실패 검사: `atugcc_compile_fail(name regex [libs...])` — 추가 인자를 링크(`atugcc_engine`). 변이 A(FORBIDDEN 줄을 주석으로)에서 빌드가 링크까지 성공해야 "built"로 실패하기 때문.
- D5. 시나리오 테스트 없음(spec Assumption 9).

## Units
| Unit | File | Change (what, where, AC) | Check | Risky | Author | Reviewer | Tokens (in / out) | Status |
|---|---|---|---|---|---|---|---|---|
| U1 | `include/atugcc/engine/recording.hpp`, `src/engine/backend_access.hpp`, `src/engine/recording.cpp`, `CMakeLists.txt`, `modules/atugcc/engine.cppm` | 타입·Recorder·export (§2.1, §2.2, D1–D3) | build `atugcc_engine` 두 preset, 경고 0; `contract_check.py` 0 | yes (새 공개 헤더, 리스너 재진입·수명) | agy flash; review fix lead (small): include 보강, 쓰지 않는 전방 선언 지움 | codex luna (high): 1건(`<utility>` 없음) → 고침; 재리뷰 none | luna 114k / 4k, 재리뷰 192k / 4k | done |
| U2 | `tests/engine/test_recording.cpp`, `tests/modules/test_engine_module.cpp`, `tests/CMakeLists.txt` | AC-2, AC-3, AC-4, AC-7 | `--gtest-filter "Record*:Engine*"` 두 preset + `linux-x64-asan` | no | agy flash; review fix lead (small): 리스너 테스트 셋 강화 | cpp-reviewer: 실패할 수 없는 테스트 3건 + 사소 2건 → 고침; 재리뷰: 닫힘 | — | done |
| U3 | `tests/compile_fail/recorder_add_outside.cpp`, `tests/CMakeLists.txt` | AC-8 (D4) | `compile_fail.recorder_add_outside` 두 preset; 변이 A | no | lead (small) | cpp-reviewer: none | — | done |
| U4 | `.agent/rules/impl.md`, `docs/specs/060_01_engine_backends.md`, `docs/agent_todo.md`, `docs/known_issues_deferred.md` | AC-6 (§2.4, §8) | `lint_docs.py` exit 0 | no | lead | cpp-reviewer: 2건(규칙 19가 지킬 수 없는 문장, 규칙 13에 logger·recorder 수명 없음) + plan 문구 → 고침; 재리뷰: plan 표 한 칸 → 고침 | — | done |
