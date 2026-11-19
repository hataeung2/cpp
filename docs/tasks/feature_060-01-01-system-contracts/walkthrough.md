# Walkthrough 060-01-01: 엔진 시스템 공통 계약

## Result
첫 엔진 시스템(060-02)이 생기기 전에, 모든 시스템에 복사될 계약을 바꾸기 쉬운 모양으로 고쳤다.
- [`recording.hpp`](/include/atugcc/engine/recording.hpp): `RecordedCall{system, op, args}`(`==`는 `= default`), `toString` → `window.resize(800, 600)`, `Recorder`(순서대로 모음, `lines()`, `clear()`, 리스너 하나).
- **실수 방지 원칙(090-15)의 첫 엔진 적용**:
  - 단계 1: `Recorder::add`는 `core::PassKey<detail::BackendAccess>`를 받는다. 정의는 설치하지 않는 [`src/engine/backend_access.hpp`](/src/engine/backend_access.hpp)에만 있어 사용자 코드와 리스너는 기록할 수 없다(컴파일 실패 검사 `recorder_add_outside`).
  - 단계 2: 리스너는 사본을 받고, `add`는 리스너를 부르는 동안 꺼내 들고 `ScopeExit`으로 되돌린다. 리스너 안의 `clear`·`setListener`·예외 모두 정의된 동작이다.
  - 단계 4: 스레드와 `calls()` 참조 수명은 `CONTRACT:` 이유와 함께 주석.
- [impl.md](/.agent/rules/impl.md) §5a: 엔진은 Tracer를 모른다(머리말), 규칙 6(기록은 `RecordedCall`), 13(`logger`, `recorder` 설정), 새 규칙 15 로그, 16 시스템 사이 의존, 17 적합성 테스트, 18 오류 값, 19 모듈 테스트.
- 모듈 `atugcc.engine`이 `RecordedCall`, `Recorder`, `toString`을 내보낸다.

Evidence: [testrecord.md](testrecord.md) (두 preset 74/74, 경고 0, ASan, 변이 넷).

## 리뷰가 바꾼 것
처음 테스트는 "리스너 안에서 자기를 바꿔도 안전하다"를 확인하지 못했다. 리스너가 바꾼 뒤에 자기 상태를 읽지 않아, 실행 중인 리스너를 지우는 구현도 통과했다. 이제 바꾼 뒤 힙에 있는 캡처를 읽고, 그런 구현은 ASan에서 heap-use-after-free로 실패한다(R6). 규칙 19는 `add`·`detail`이 모듈 테스트에서 쓰일 수 없다는 예외를 얻었다.

## Follow-ups
- [KI-062](/docs/known_issues_deferred.md): `Recorder` → Tracer 연결 코드를 별도 타깃 `atugcc_engine_trace`로(레슨 밖의 요구가 생길 때). 첫 연결은 첫 엔진 레슨의 유닛.
- 규칙 15–17을 처음 따르는 것은 060-02(todo 노트).

## Notes
- `lead (fallback)` 단위 없음. U3는 `lead (small)`, U1·U2의 리뷰 수정은 `review fix lead (small)`.
