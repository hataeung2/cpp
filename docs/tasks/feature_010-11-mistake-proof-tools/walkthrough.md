# Walkthrough 010-11: core 실수 방지 도구

## Result
실수 방지 원칙(090-15)의 단계 1·2를 한 줄로 쓰게 하는 core 도구와, "이 코드는 컴파일되면 안 된다"를 테스트로 고정하는 방법을 만들었다.
- [`PassKey<Owner>`](/include/atugcc/core/pass_key.hpp): `Owner`만 부를 수 있는 함수. private 생성자, 복사·이동 삭제, **사용자 정의 소멸자**(Clang은 복사·이동 삭제만으로는 trivially copyable로 보아 `bit_cast` 위조가 컴파일됐다; 컴파일 실패 검사가 찾음).
- [`ScopeExit<F>`](/include/atugcc/core/scope_exit.hpp): 스코프를 벗어날 때 정리, `release()`, 던질 수 있는 정리 함수는 컴파일 오류(`requires std::is_nothrow_invocable_v<F&>`).
- 둘 다 모듈 `atugcc.core`가 내보낸다.
- 컴파일 실패 검사(저장소 첫 사례): `tests/compile_fail/<name>.cpp`(`// FORBIDDEN:` 줄 하나) + `atugcc_compile_fail(name regex)`. [`run_compile_fail.cmake`](/tests/compile_fail/run_compile_fail.cmake)가 원본 시각을 갱신해 다시 컴파일하고, 빌드 실패 + 기대한 문구 + 출력의 모든 오류가 그 파일의 FORBIDDEN 줄일 때만 통과한다(`VSLANG=1033`으로 MSVC 문구는 영어). 사용법: [tests/README.md](/tests/README.md), 규칙: [test.md](/.agent/rules/test.md) §2.

Evidence: [testrecord.md](testrecord.md) (두 preset 73/73, 경고 0, 변이 A·B 두 preset, C).

## 리뷰가 바꾼 것
리뷰와 컴파일 실패 검사 자체가 이 작업의 원칙("사람은 실수한다")을 그대로 보여 주었다: 처음 설계의 "복사를 막으면 위조 불가"(Clang에서 거짓), "정규식이면 엉뚱한 실패를 걸러냄"(다른 줄의 오류와 섞이면 거짓), "변이 A는 그 줄을 지움"(표시까지 지워 다른 이유로 실패)이 모두 실행으로 드러나 고쳐졌다.

## Follow-ups
없음. MSVC에서 헤더 안의 오류가 검사로 잡히지 않는 경우(R7)는 같은 결함을 단위 테스트 빌드가 잡으므로 남기지 않는다.

## Notes
- `lead (fallback)` 단위 없음. U3·U4는 `lead (small)`, U1·U2의 리뷰 수정은 `review fix lead (small)`.
