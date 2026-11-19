# Test record 010-11: core 실수 방지 도구

- Spec: [010_11_mistake_proof_tools.md](/docs/specs/010_11_mistake_proof_tools.md), plan: [plan.md](plan.md)
- Branch: `feature/010-11-mistake-proof-tools`

## Runs
| Run | Command | Code | Result | Notes |
|---|---|---|---|---|
| R1 | `build.py --preset windows-x64-debug --target atugcc_core` | U1 | exit 0, 경고 0 | |
| R2 | `build.py --preset windows-x64-debug --gtest-filter "PassKey*:ScopeExit*:CoreModule*"` | U1 + U2 | 14/14 | |
| R3 | `build.py --preset <p> --target compile_fail_<name>` 세 타깃, 두 preset | U3 첫 판 | 각각 빌드 실패 | 문구 수집. Clang에서 `pass_key_bit_cast`가 `-Werror,-Wunused-variable`로 실패함: 엉뚱한 이유. `[[maybe_unused]]` 뒤 다시 빌드하니 **bit_cast 위조가 Clang에서 컴파일됨**(복사·이동을 삭제해도 Clang은 trivially copyable로 봄) |
| R4 | R3의 bit_cast를 `~PassKey() {}` 뒤 linux-x64-debug | U1 수정 | 실패: `is_trivially_copyable_v<atugcc::core::PassKey<…>>' evaluated to false` | 두 컴파일러 모두 막힘. `PassKey.*` 두 preset 통과 |
| R5 | 변이 A(첫 판 스크립트) windows | U3 | 세 검사 각각 실패 | 실패 수가 1→2→3으로 쌓임: 백업에서 되돌린 원본이 예전 시각이라 Ninja가 다시 컴파일하지 않음 → `run_compile_fail.cmake`가 원본 시각을 갱신하도록 고침 |
| R6 | 변이 A·B, windows-x64-debug와 linux-x64-debug (최종 스크립트) | U3 최종 | 여섯 변이 모두 그 검사만 실패. A: `COMPILE_FAIL_BAD: compile_fail_<name> built`. B(`main` 첫 줄에 `static_assert(sizeof(int) == 0, …)`, FORBIDDEN 줄은 그대로): `COMPILE_FAIL_BAD: error at <name>.cpp line <n>` | 되돌린 뒤 `--label unit` 7/7 |
| R7 | 변이 C: `ScopeExit` 소멸자를 `f_(0)`으로 망가뜨려 `compile_fail_scope_exit_throwing` 빌드, 두 preset | 임시, 되돌림(`cmp` 같음) | Clang: 오류가 `scope_exit.hpp:25:13`에도 찍힘 → 판정 스크립트의 "모든 오류가 FORBIDDEN 줄" 조건에 걸림. MSVC: CTAD 오류 하나만 찍힘 → 검사로는 잡히지 않음 | MSVC에서는 같은 결함을 `ScopeExit.*` 단위 테스트의 빌드가 잡는다(전체 빌드 실패). 리뷰가 짚은 "헤더 안 오류" 경우의 확인 |
| R8 | `build.py --preset windows-x64-debug --test --report` | 모든 단위 | exit 0, 73/73, 경고 0 | report `out/test-reports/windows-x64-debug/20261119-113945/`; gtest JSON: PassKey 2, ScopeExit 5, CoreModule 5, failures 0 |
| R9 | `build.py --preset linux-x64-debug --test --report` | 모든 단위 | exit 0, 73/73, 경고 0 | report `out/test-reports/linux-x64-debug/20261119-114306/`; gtest JSON 위와 같음 |
| R10 | `lint_docs.py` | 문서 | 0 error, 0 warning | |

## Acceptance criteria
| AC | Evidence | Result |
|---|---|---|
| AC-1 | R8, R9 | Pass |
| AC-2 | `PassKey.OwnerCanCall` (R8, R9) | Pass |
| AC-3 | `compile_fail.pass_key_outsider`, `compile_fail.pass_key_bit_cast`, `compile_fail.scope_exit_throwing` (R8, R9). 문구: MSVC `C2248 … cannot access private member`, `C2672 'std::bit_cast': no matching overloaded function`, `'ScopeExit': the associated constraints are not satisfied`; Clang `calling a private constructor of class 'atugcc::core::PassKey…'`, `is_trivially_copyable_v<atugcc::core::PassKey…>' evaluated to false`, `constraints not satisfied for class template 'ScopeExit'` | Pass |
| AC-4 | `ScopeExit.RunsOnNormalExit`, `RunsOnException`, `ReleaseCancels`, `NestedRunInReverseOrder`, `TypeTraits` (R8, R9) | Pass |
| AC-5 | R6: 두 preset, 각 파일의 FORBIDDEN 줄을 주석으로 바꾸면 그 검사만 "built"로 실패. 덧붙여 B(다른 줄의 오류)와 C(헤더 안의 오류, Clang)도 실패 | Pass |
| AC-6 | `CoreModule.MistakeProofTools`: `import atugcc.core;`만, CTAD 포함 (R8, R9) | Pass |

Scenario: 없음(spec Assumption 7).

## Reviews
| Unit | Reviewer | Question | Findings | Resolution |
|---|---|---|---|---|
| U1 | codex luna (high) | §2.1, Assumptions 1–4·6, D1·D2; 키를 만들 다른 길, ScopeExit 예외·release, 모듈 CTAD | none | — |
| U1 수정 | codex luna (resume) | `~PassKey() {}`가 Owner 호출을 유지하고 새 길을 열지 않는가, 경고 | none | — |
| U2 | cpp-reviewer | 각 테스트가 AC를 검사하는가, 헛돌 수 있는가 | 1건: `static_assert(is_nothrow_invocable_v<테스트의 람다>)`는 실패할 수 없음. 참고: Clang에서 `!is_trivially_copyable`이 성립하는지 확인 못 함 | 지움. 참고는 R3·R4에서 실제로 성립하지 않았음이 드러나 U1을 고침 |
| U3, U4 | cpp-reviewer | 잘못 통과할 수 있나, FORBIDDEN 없이 빌드되나, CTest 연결, 문서 | 6건: (1)(2) 정규식이 FORBIDDEN 줄에 묶이지 않음, (3) "다른 이유로 실패하면 통과 안 함"이 정규식만으로는 거짓, (4) 병렬 ctest 경합, (5) 쓰지 않는 `Vault`, (6) plan D3 문구 | (1)–(3) `run_compile_fail.cmake`가 스스로 판정(빌드 실패, 기대 문구, 그 파일의 모든 오류가 FORBIDDEN 줄); (4) `RESOURCE_LOCK`; (5) 지움; (6) 고침 |
| U3 재리뷰 | cpp-reviewer (resume) | 위 수정이 새 잘못 통과를 만들지 않는가 | 3건: 헤더 안의 오류가 줄 검사를 빠져나감, MSVC `(줄,열)` 형식, bit_cast 파일의 낡은 주석 | 출력 전체의 모든 오류를 그 파일의 FORBIDDEN 줄로 한정, `(줄,열)` 허용, 주석 고침. R6·R7로 확인 |

추가(리뷰 밖, lead): MSVC가 비영어 설치에서 문구를 번역하면 정규식이 헛되이 실패하므로 `run_compile_fail.cmake`가 빌드할 때 `VSLANG=1033`.
Cross-family: U1(위험 단위)은 agy(Gemini) 작성, codex luna(GPT) 리뷰.
