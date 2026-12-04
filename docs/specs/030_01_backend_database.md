---
id: 030-01
title: atugcc::backend 구조와 첫 시스템 Database — facade, backend 인터페이스, scripted backend
depends_on: [060-01]
unblocks: [030-02]
approved: 2026-12-04
---

# Spec 030-01: atugcc::backend 구조와 첫 시스템 Database

## 0. Assumptions (please review)
[impl.md](/.agent/rules/impl.md) §5a는 "`atugcc::backend`(030-01)도 같은 절을 따르고, 엔진 전용 규칙(6 headless, 11 handle, 12 앱과 단계) 중 무엇을 적용할지는 030-01이 정한다"고 적었다. 아래가 그 결정이다.

| # | Decision | Rejected alternative | Why |
|---|---|---|---|
| 1 | **이 작업은 구조 + 첫 시스템 `Database`의 공개 API + 항상 빌드되는 `scripted` backend까지.** PostgreSQL backend(libpqxx)는 030-02 | (a) 인터페이스만 정하고 구현 없이 끝냄; (b) 030-01과 030-02를 한 작업으로 | (a) 구현이 하나도 없으면 인터페이스가 쓸 만한지 테스트로 확인할 수 없다. (b) 외부 의존과 KI-065(Windows 링크)가 섞이면 리뷰 단위가 커진다 |
| 2 | **층: `core` ← `libs` ← `backend`.** `backend`와 `engine`은 형제이고 서로 의존하지 않는다 | backend가 engine 위(엔진의 `Recorder`, `EngineError`를 씀) | DB 접근은 게임이 아닌 프로그램도 쓴다. 엔진을 링크해야 DB를 쓸 수 있으면 안 된다 |
| 3 | **facade `atugcc::backend::Database`** (`include/atugcc/backend/database.hpp`): 이동만 됨, PIMPL, `static Expected<Database> create(const DatabaseConfig&)`, `availableBackends()`. §5a 규칙 2, 3, 4, 5, 13, 14, 15, 17, 18, 19를 그대로 적용 | 템플릿/concept backend | 060-01 Assumption 2와 같은 이유: backend 타입(`pqxx::connection`)이 공개 헤더에 새지 않는다. 가상 호출 비용은 네트워크 왕복에 비하면 없다 |
| 4 | **값은 텍스트로 주고받는다**: 결과 칸은 `std::optional<std::string>`(NULL은 `nullopt`), 변환은 `Row::get<T>(i)`가 `std::from_chars`로 하고 `Expected<T>`(`NullValue`, `TypeMismatch`)를 돌려준다 | 칸마다 `std::variant<int64, double, string, ...>` | libpq의 기본 결과 형식이 텍스트다. variant는 backend마다 타입 대응표를 만들어야 하고 scripted backend의 스크립트가 길어진다. 정수·실수·문자열·bool이면 데모와 레슨에 충분하다 |
| 5 | **매개변수는 위치 기반 `$1..$n`, 타입 `Param`**: 문자열, 정수, 실수, bool, `nullptr`(NULL)에서 암시적으로 만들어진다. `query("... WHERE id = $1", {42})`. SQL에 값을 이어 붙이는 API는 없다 | `std::string` 목록, 이어 붙이기 | 이어 붙이기는 SQL injection을 만든다. 오용을 컴파일에서 막는 쪽(Core: misuse not compile): 매개변수 없이 값을 넣을 길이 없다 |
| 6 | **연산은 두 개: `query(sql, params) -> Expected<QueryResult>`, `execute(sql, params) -> Expected<std::uint64_t>`**(바뀐 행 수). 문장마다 자동 커밋 | 트랜잭션 객체, prepared statement, 비동기 | 지금 쓰는 곳(샘플, 030-02의 데모)이 둘로 충분하다. 트랜잭션은 필요해지는 작업이 더한다(§6) |
| 7 | **headless에 해당하는 `scripted` backend(항상 빌드)**: 호출자가 `DatabaseScript`에 "이 SQL과 매개변수가 오면 이 결과"를 넣고, backend는 받은 문장을 순서대로 기록한다(`DatabaseScript::received()`, 결정적 텍스트 `toString`). 스크립트에 없는 문장은 `QueryFailed`. 설정에서 `DatabaseScript*`로 넘긴다(소유하지 않음, §5a 규칙 13처럼) | (a) SQLite 같은 진짜 DB를 기본 backend로; (b) 엔진 `Recorder`를 씀 | (a) 새 의존이 생기고 결과가 DB 구현에 묶인다. scripted는 의존 없이 테스트·CI·레슨에서 결정적으로 돈다(§5a 규칙 6의 뜻). (b) Assumption 2의 층 규칙에 어긋난다 |
| 8 | **`Recorder`를 core로 옮기지 않는다.** scripted backend는 자기 기록(`received()`)만 갖는다 | 엔진의 `Recorder`/`RecordedCall`을 core로 옮겨 engine과 backend가 같이 씀 | 옮기면 060-01-01의 공개 헤더와 `BackendAccess`의 PassKey를 바꾸는 별도 작업이 된다. 두 번째 기록 사용처가 생기면 그때 KI로 다시 본다(§6) |
| 9 | **오류 타입 `atugcc::backend::BackendError`**: `BackendNotBuilt`, `InvalidConfig`, `ConnectFailed`, `QueryFailed`, `NullValue`, `TypeMismatch`. `Expected<T>`, `toString`. 자세한 문구(서버 메시지)는 config의 `logger`로(§5a 규칙 15, 18) | `EngineError` 재사용, `std::string` 오류 | 층 규칙(Assumption 2). 호출자가 다르게 행동할 값만 둔다: 연결 실패는 재시도, 질의 실패는 SQL 수정, 변환 오류는 타입 수정 |
| 10 | **스레드: 여러 스레드에서 불러도 안전**(facade 안의 mutex로 한 번에 한 문장). 메인 스레드 제한(§5a 규칙 8) 없음 | 메인 스레드만, 또는 "한 스레드에서만" 주석 계약 | DB에는 창처럼 메인 스레드 제약이 없다. libpqxx 연결은 동시 사용이 안전하지 않으므로, 막거나(안전하게) 오류를 내야 한다(Core). mutex 비용은 네트워크 왕복보다 작다 |
| 11 | **§5a 엔진 전용 규칙 중 적용하지 않는 것**: 7 경계 단위(프레임 개념 없음, 대신 "문장 하나가 경계 한 번"), 8 스레드(Assumption 10), 11 handle(DB가 내주는 리소스 없음), 12 앱과 단계(엔진 `App` 개념) | 전부 적용 | 프레임과 GPU 리소스를 전제로 한 규칙이다 |
| 12 | **CMake: `atugcc_backend` STATIC 타깃**(`src/backend/CMakeLists.txt`), `atugcc_core`에 PUBLIC 링크. 옵션 `ATUGCC_BACKEND_DATABASE_BACKENDS`, 기본 `scripted`. 모듈 `atugcc.backend`(`modules/atugcc/backend.cppm`)와 모듈 테스트(§5a 규칙 19) | SHARED 라이브러리 | 060-01 Assumption 11과 같다. KI-065(libpqxx DLL과 LNK2005)는 030-02가 libpqxx를 static으로 링크해 푸는 쪽이 유력하다: backend를 우리 DLL로 감싸도 그 DLL 안에서 같은 충돌이 난다(`atugcc_core`를 함께 링크하므로) |
| 13 | **`ATUGCC_ENABLE_PQXX`와 샘플은 이 작업에서 바꾸지 않는다.** 030-02가 `postgres`를 `ATUGCC_BACKEND_DATABASE_BACKENDS`의 값으로 더하고, 그때 `ATUGCC_ENABLE_PQXX`를 그 값으로 바꾸거나 남길지, 샘플이 facade를 쓰게 할지(KI-064) 정한다 | 지금 옵션을 바꿈 | 이 작업에는 PostgreSQL 코드가 없다 |
| 14 | **시나리오 테스트 1개, 레슨 없음**: 시나리오 `scenario_database_scripted`(스크립트로 사용자 목록 조회 → 값 변환 → 없는 문장의 오류). 레슨은 Phase 3 범위 밖 | 레슨 추가 | 작업 공통 원칙의 시나리오 요구는 패턴·엔진 작업에 대한 것이지만, 사용자 흐름("연결 → 질의 → 값 꺼내기 → 실패 처리")이 한눈에 보이는 테스트가 API의 쓸모를 보여 준다. 레슨은 엔진 기능에 대한 원칙이다 |

## 1. Objective
Phase 3 `atugcc::backend` 레이어의 모양을 정하고 첫 시스템 `Database`를 만든다. 외부 의존(libpqxx 등)을 교체 가능한 backend 뒤에 두라는 규칙([impl.md](/.agent/rules/impl.md) §5)을 엔진 밖에서 처음 적용한다. 030-02(PostgreSQL backend)가 libpqxx를 이 facade 뒤에 넣고, 샘플의 직접 `pqxx` 사용(KI-064)을 없앤다.

## 2. Requirement Details

### 2.1 Public API Surface
`include/atugcc/backend/error.hpp`
```cpp
namespace atugcc::backend {
enum class BackendError { BackendNotBuilt, InvalidConfig, ConnectFailed, QueryFailed, NullValue, TypeMismatch, NoSuchColumn };  // NoSuchColumn: plan D1
template <typename T> using Expected = std::expected<T, BackendError>;
[[nodiscard]] std::string_view toString(BackendError error) noexcept;
}
```
`include/atugcc/backend/database.hpp`
```cpp
namespace atugcc::backend {
enum class DatabaseBackend { Scripted, Postgres };          // every value always declared (§5a rule 5)

class Param {                                               // implicit from string_view, integral, floating, bool, nullptr_t
public:
    Param(std::string_view text); Param(std::integral auto v); Param(std::floating_point auto v); Param(bool v); Param(std::nullptr_t);
    [[nodiscard]] const std::optional<std::string>& text() const noexcept;
};

class Row {
public:
    [[nodiscard]] std::size_t size() const noexcept;
    template <typename T> [[nodiscard]] Expected<T> get(std::size_t column) const;         // T: integral, floating, bool, std::string, std::optional of those; the only access (plan D1)
};

struct QueryResult {
    std::vector<std::string> columns;
    std::vector<Row> rows;
    [[nodiscard]] std::optional<std::size_t> column(std::string_view name) const;
};

class DatabaseScript;                                       // scripted backend's expectations and record

struct DatabaseConfig {
    DatabaseBackend backend = DatabaseBackend::Scripted;
    std::string connection;                                 // backend-specific (Postgres: libpq conninfo); never logged
    DatabaseScript* script = nullptr;                       // Scripted: required, else InvalidConfig
    core::Logger* logger = nullptr;
};

class Database {
public:
    [[nodiscard]] static Expected<Database> create(const DatabaseConfig& config);
    [[nodiscard]] static std::vector<DatabaseBackend> availableBackends();
    [[nodiscard]] Expected<QueryResult> query(std::string_view sql, std::initializer_list<Param> params = {});
    [[nodiscard]] Expected<std::uint64_t> execute(std::string_view sql, std::initializer_list<Param> params = {});
    // move-only, PIMPL
};
}
```
`include/atugcc/backend/database_script.hpp`: `DatabaseScript` — `expect(sql, params, QueryResult)`, `expectFailure(sql, params)`, `received() -> const std::vector<ReceivedStatement>&`, `toString(const ReceivedStatement&)`. 정확한 멤버 이름은 plan에서 정하고 §5a 규칙 19의 모듈 테스트가 모두 쓴다.

`modules/atugcc/backend.cppm`: 모듈 `atugcc.backend`, 위 헤더의 wrapper.

### 2.2 Internal Implementation
- `src/backend/database_backend.hpp`: 순수 추상 `DatabaseBackendImpl`(이름은 plan에서): `query`, `execute`, 3개 이하 함수. 공개 헤더에 나오지 않음.
- `src/backend/database.cpp`: facade, mutex, `create`의 `switch`, 설정 검사.
- `src/backend/backends/scripted_database.cpp`: 스크립트 대조(문장 텍스트와 매개변수 텍스트가 같으면 일치), 기록.
- `src/backend/error.cpp`: `toString`.
- `src/backend/CMakeLists.txt`: `atugcc_backend` STATIC, 옵션 `ATUGCC_BACKEND_DATABASE_BACKENDS`(기본 `scripted`; 모르는 값은 configure 오류), 최상위에서 `add_subdirectory`, 설치·export는 `atugcc_engine`과 같은 방식.

### 2.3 Platform Specifics
없음. 표준 C++만 쓴다.

## 3. C++ Standard Evolution
| Approach | Standard | Description |
|---|---|---|
| Legacy | C++11/14/17 | 실패를 예외나 `bool` + 출력 인자로; 매개변수를 `printf`식 문자열 조립으로 |
| Modern | C++20 | `std::integral`/`std::floating_point` concept로 `Param` 생성자를 제한, `std::from_chars`로 지역 설정 없는 변환 |
| Latest | C++23 | `std::expected`로 연결·질의·변환 실패를 값으로 |

참고 페이지: 이미 있는 `docs/cpp_evolution/` 중 expected·concepts 페이지에 링크만 한다(새 페이지 없음).

## 4. Edge Cases
- [ ] Thread safety: facade mutex(Assumption 10); 여러 스레드가 한 `Database`에 동시에 질의하는 테스트.
- [ ] Resource lifetime: `DatabaseScript`와 `logger`는 `Database`보다 오래 산다(설정 규칙, §5a 규칙 13). `QueryResult`는 값이라 연결이 닫혀도 유효.
- [ ] Platform differences: 없음(표준 C++).
- [ ] Concept constraints: `Param`이 포인터(`const char*` 제외)나 사용자 타입에서 만들어지지 않음 — compile-fail 테스트(`tests/compile_fail/`).
- [ ] ODR: 템플릿 `Row::get<T>`는 헤더 안 inline, 명시적 특수화 없음.
- [ ] UB: `from_chars` 범위 밖 값은 `TypeMismatch`; `bool`은 `t`/`f`/`true`/`false`/`1`/`0`만.
- [ ] 연결 문자열은 로그에 남기지 않는다(비밀번호).
- [ ] `Database`에서 이동해 나간 객체의 호출: 오류 또는 컴파일 금지 — plan에서 정함.

## 5. Acceptance Criteria
| ID | Criterion | Verified by |
|---|---|---|
| AC-1 | `Database::create`가 `Scripted`로 성공, `script = nullptr`이면 `InvalidConfig`, 빌드에 없는 `Postgres`면 `BackendNotBuilt` | 단위 테스트 |
| AC-2 | scripted backend: 스크립트한 문장은 결과를, 없는 문장은 `QueryFailed`를 돌려주고, 받은 문장을 순서대로 기록 | 단위 테스트, 시나리오 |
| AC-3 | `Row::get<T>`: int, int64, double, bool, string 변환; NULL은 `NullValue`, 형식 오류·범위 밖은 `TypeMismatch`, 없는 열 번호는 `NoSuchColumn`(plan D1) | 단위 테스트 |
| AC-4 | `Param`: 정수·실수·bool·문자열·`nullptr`에서 만들어지고 다른 타입은 컴파일 안 됨 | 단위 테스트 + compile-fail |
| AC-5 | conformance 테스트 `tests/backend/database_conformance.cpp`가 `availableBackends()`의 모든 값에 대해 돈다(지금은 scripted만) | ctest |
| AC-6 | 여러 스레드 동시 질의가 TSan 보고 없이 끝남 | `linux-x64-tsan` |
| AC-7 | 공개 헤더는 표준·atugcc 헤더만 포함; `import atugcc.backend;`만 하는 모듈 테스트가 모든 공개 이름을 씀 | 헤더 검사 테스트, 모듈 테스트 |
| AC-8 | Windows·Linux debug 전체 suite 통과, 경고 0; 기본 configure에 새 vcpkg 패키지 없음 | `build.py --test` 두 preset |
| AC-9 | impl.md §5에 backend 규칙(어느 §5a 규칙을 적용하는지)이 적힘; docs gate 통과 | `lint_docs.py` |

## 6. Out of Scope
- PostgreSQL backend, `ATUGCC_ENABLE_PQXX` 정리, 샘플이 facade를 씀 — 030-02 (KI-064, KI-065).
- 트랜잭션, prepared statement, 비동기 질의, 연결 풀 — 필요해지는 작업이 더함(KI로 등록).
- `Recorder`를 core로 옮겨 engine과 backend가 함께 씀 — KI로 등록, 두 번째 사용처가 생길 때.
- 레슨.

## 7. Dependencies & Backends
새 외부 의존 없음. 이 작업이 backend 인터페이스 자체를 만든다.

## 8. Documentation Updates
| Document | Section | Change |
|---|---|---|
| [impl.md](/.agent/rules/impl.md) | §5, §5a 머리 | `atugcc::backend` 규칙: 층, 적용하는 §5a 규칙 번호, scripted backend |
| [README.md](/README.md) | 구조 트리 `backends/` 줄, 기능 목록 | `include/atugcc/backend/`, `src/backend/`, `atugcc.backend` 모듈 |
| [docs/agent_todo.md](/docs/agent_todo.md) | Phase 3 | 030-01 링크·상태 |
| [docs/known_issues.md](/docs/known_issues.md) | 새 KI | 트랜잭션 등, Recorder 위치 |
| [tests/README.md](/tests/README.md) | 테스트 목록 | `tests/backend/`, 시나리오 |

## 9. Technical Constraints
- Compiler: MSVC (VS 2026) / Clang 20 with libstdc++ 14 (Linux)
- CMake: 4.0+ (C++20 modules always on)
- C++ Standard: C++23 (C++20 minimum)

## 10. Context & References
- [impl.md](/.agent/rules/impl.md) §5, §5a; [060-01](/docs/specs/060_01_engine_backends.md), [060-01-01](/docs/specs/060_01_01_system_contracts.md)
- [include/atugcc/engine/error.hpp](/include/atugcc/engine/error.hpp), [src/engine/CMakeLists.txt](/src/engine/CMakeLists.txt), [modules/atugcc/engine.cppm](/modules/atugcc/engine.cppm)
- [include/atugcc/core/logger.hpp](/include/atugcc/core/logger.hpp)
- [030-03](/docs/specs/030_03_pqxx_vcpkg.md), KI-064, KI-065

## 11. Implementation Plan
- [ ] 공개 헤더: `error.hpp`, `database.hpp`, `database_script.hpp`, 모듈 wrapper
- [ ] `src/backend/`: 인터페이스, facade, scripted backend, CMake
- [ ] 테스트: 단위, conformance, compile-fail, 모듈, 헤더 검사, 시나리오, TSan
- [ ] 문서(§8)

## 12. Verification Plan
- [ ] `py -3 .agent/scripts/build.py --preset windows-x64-debug --test --report`, `linux-x64-debug` 같게
- [ ] `--label scenario`; `linux-x64-tsan`
- [ ] Every AC row has its evidence in `testrecord.md`

## History / Amendments
- 2026-12-04: drafted (user: 030-01 then 030-02 next).
- 2026-12-04: approved by the user.
- 2026-12-04 (plan D1): `Row` has no `operator[]`; `Row::get<T>` is the only access and a column index out of range returns the new value `BackendError::NoSuchColumn` (§2.1, AC-3). Public aggregate members default to `{}` so a designated initializer may leave any of them out without a Clang `-Wmissing-designated-field-initializers` warning. §2.1 and AC-3 are updated to match.
- 2026-12-04 (§8): `tests/README.md` unchanged: it lists test kinds and their file patterns (`tests/<module>/test_<name>.cpp`, `scenario_<flow>.cpp`, `compile_fail/<name>.cpp`), which already cover the new tests; it lists no module folders and no conformance tests (the engine's neither).
