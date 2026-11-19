# Walkthrough 090-15: 실수 방지 원칙

## Result
"사람은 실수한다"(사용자 결정 2026-11-19)를 프로젝트 전체의 개발 원칙으로 만들었다.
- **Core 한 줄**([impl.md](/.agent/rules/impl.md) `## Core`): 오용은 컴파일되지 않게, 안 되면 안전하게, 안 되면 오류로; 주석만의 금지는 `CONTRACT: <why>`. 모든 sub-agent 프롬프트에 붙는다. Core 한도 1536 → 1792 바이트(지금 약 1657).
- **impl.md §1a**: 단계 4개와 각 단계의 도구(010-11 `PassKey`, `ScopeExit`, 컴파일 실패 검사), 태그 형식, 검사기가 보는 것, 기대치(실수를 막지 악의는 못 막는다, 신뢰 경계는 프로세스 경계).
- **검사기** [contract_check.py](/.agent/scripts/contract_check.py), 문서 gate가 ERROR로 부른다: `include/`·`modules/` 주석의 금지 문구에 `CONTRACT:`가 없을 때, 라이브러리 밖에서 `namespace atugcc…::detail`을 열 때.
- **리뷰 항목**([delegation.md](/.agent/rules/delegation.md) §8): 더 높은 단계로 할 수 있었던 제약, 성립하지 않는 `CONTRACT:` 이유.
- 걸리던 두 곳: `logger.hpp`의 signal handler 금지에 `CONTRACT:` 이유, `engine/error.hpp`의 설계 설명 문장을 바꿔 씀.

Evidence: [testrecord.md](testrecord.md) (두 preset 73/73, 경고 0, script tests 191, AC-2 변이).

## 리뷰가 바꾼 것
검사기가 `naming_check.py`의 토큰 패턴을 그대로 쓰면, 저장소에 이미 있는 숫자 구분자(`1'000`, `span_timing.hpp`)나 `u8R"(…)"` 뒤의 주석을 잘못 읽어 금지 문구를 놓치거나 리터럴 안의 가짜 `CONTRACT:`를 태그로 셀 수 있었다. 검사기가 두 형식을 아는 자기 패턴을 갖게 했고, `using namespace`, `inline detail`, 다른 확장자도 다룬다.

## Follow-ups
- [KI-061](/docs/known_issues.md): 문구 검사에 걸리지 않는 주석 제약 다섯 곳(`ring_buffer.hpp` payload 수명·스레드, `observer.hpp` Subject 스레드, `ScopedSpan` 수명, `log_registry.hpp`). 그 헤더의 작업이 높은 단계로 올린다.
- [KI-060](/docs/known_issues.md)에 덧붙임: `naming_check.py`의 같은 토큰 결함. 고친 패턴을 그쪽으로 옮길 수 있다.

## Notes
- `lead (fallback)` 단위 없음. U3·U4는 `lead (small)`, U1·U2의 리뷰 수정은 `review fix lead (small)`.
