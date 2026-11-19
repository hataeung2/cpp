# Walkthrough 060-01: 엔진 backend 구조

## Result
Phase 6 엔진이 따를 구조를 정하고, 그 규칙대로 빌드되는 빈 엔진 타깃을 만들었다.
- 규칙: [impl.md](/.agent/rules/impl.md) §5a, 14개(층, facade + PIMPL, 숨긴 backend 인터페이스, 고르기, 기록하는 headless, 경계 단위, 스레드, vcpkg 의존, 이름, 리소스 handle, 앱과 프레임 단계, 지정 초기화 설정, 인터페이스 크기). 엔진 비교(Unreal, Godot, Bevy, Unity, sokol, The Machinery)에서 가져온 네 가지(handle, 기록하는 headless, 앱·단계, 설정 구조체)가 규칙 6, 11–14다.
- 코드: `atugcc_engine` STATIC 타깃(`atugcc_core`에 PUBLIC 링크), [`error.hpp`](/include/atugcc/engine/error.hpp)(`EngineError`, `Expected`, `Result`, `toString`), 모듈 [`atugcc.engine`](/modules/atugcc/engine.cppm).
- 테스트: `EngineError`(AC-2), `EngineHeaders`(AC-3: 공개 엔진 헤더는 표준·atugcc 헤더만, 서드파티 헤더를 넣으면 실패함을 변이로 확인), `EngineModule`(AC-4).
- 사용자 결정(2026-11-19): ECS의 EnTT 여부는 060-05, 수학의 GLM 여부와 둘 곳은 060-04가 정한다. 이 작업에는 시나리오 테스트가 없다(첫 엔진 시나리오는 060-02).
- 스펙 파일 이름을 `07_game_engine_adapters.md`에서 `060_01_engine_backends.md`로 바꿨다(사용자 결정 2026-11-18). [spec.md](/.agent/rules/spec.md) §5에 DONE 전인 legacy 스펙의 이름을 바꿀 수 있다는 예외를 더했다.

Evidence: [testrecord.md](testrecord.md) (두 preset 70/70, 경고 0).

## Follow-ups
- KI-060: `naming_check.py`가 main에서 원래 있던 두 이름으로 exit 1(이 작업이 만든 것은 아님). 이 작업의 표준 이름 세 개는 `ALLOWED`에 더함.
- KI-059: 네이티브 핸들(`HWND`, X11/Wayland)을 어떻게 내보낼지. 060-06이 정한다.

## Notes
- `lead (fallback)` 단위 없음. U2는 `lead (small)`, U3의 리뷰 수정은 `review fixes lead (small)`.
- 로컬에 git이 추적하지 않는 빈 폴더 `include/atugcc/adapter/`, `src/adapters/`가 있다. 저장소 변경이 아니므로 지우는 것은 사용자가 정한다.
