# CLAUDE.md — DataPersistence-FJK PoC

@DEV_ENV.md
@GIT_CONVENTION.md

## 이 프로젝트의 역할

**PoC-2: 데이터 영속성 처리** — 반도체 시료 생산주문관리 시스템의 핵심 데이터(시료, 주문)를
JSON 파일로 저장·불러오는 구조를 검증하는 Proof of Concept이다.

> 데이터 영속성 = application을 재실행해도 데이터가 유지되는 성질

---

## 기술 스택

| 항목 | 내용 |
|---|---|
| 언어 | C++17 |
| IDE / 빌드 | Visual Studio 2026 / CMake + MSBuild |
| JSON | nlohmann/json (FetchContent, `<nlohmann/json.hpp>`) |
| 테스트 | Google Test (gtest) |
| 데이터 저장 | JSON 파일 (`data/samples.json`, `data/orders.json`) |

---

## 프로젝트 구조

```
DataPersistence-FJK/
├── CMakeLists.txt          ← 빌드 정의 (nlohmann/json, gtest FetchContent)
├── CLAUDE.md               ← 이 파일
├── PRD.md                  ← PoC 요구사항 명세
├── GIT_CONVENTION.md       ← 커밋 컨벤션
├── DEV_ENV.md              ← 개발 환경 설정
├── src/
│   ├── model/
│   │   ├── Sample.h / Sample.cpp
│   │   └── Order.h  / Order.cpp
│   ├── repository/
│   │   ├── IRepository.h           ← CRUD 인터페이스 (template)
│   │   ├── SampleRepository.h / .cpp
│   │   └── OrderRepository.h  / .cpp
│   └── main.cpp            ← 8단계 데모 시나리오
├── test/
│   ├── SampleRepositoryTest.cpp
│   └── OrderRepositoryTest.cpp
└── data/                   ← 런타임 생성 (gitignore)
    ├── samples.json
    └── orders.json
```

---

## 빌드 방법

> 빌드 도구 경로는 `DEV_ENV.md` 참조.

**CMake 경로 (VS 2026 번들)**
```
C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe
```

**CMake 구성**
```powershell
$cmake = "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
& $cmake -B build -S . -G "Visual Studio 18 2026" -A x64
```

**빌드**
```powershell
& $cmake --build build --config Debug
```

**테스트 실행**
```powershell
& $cmake -E chdir build ctest -C Debug --output-on-failure
# 또는
Set-Location build
& "C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe" -C Debug --output-on-failure
```

> VS 2026은 `.sln` 대신 `.slnx` 포맷을 생성하므로 MSBuild 직접 호출 대신 `cmake --build` 사용을 권장한다.

---

## Claude의 역할 (이 공간에서)

| 할 것 | 하지 말 것 |
|---|---|
| PRD에 따른 C++ 코드 구현 | 전체 시스템(SampleOrderSystem) 기능 구현 |
| Repository 패턴으로 JSON CRUD 구현 | UI/메뉴 시스템 구현 (PoC 범위 초과) |
| Google Test로 단위 테스트 작성 | DB 연동 (이 PoC는 JSON 파일만) |
| CLAUDE.md / PRD.md 최신 상태 유지 | - |

---

## 핵심 설계 원칙

1. **Repository 패턴**: 데이터 접근 로직을 `IRepository<T>` 인터페이스로 추상화
2. **단일 책임**: Model은 데이터 구조만, Repository는 파일 I/O만 담당
3. **원자적 저장**: 저장 실패 시 기존 파일 손상 방지 (임시 파일 → 교체)
4. **ID 자동 생성**: Sample은 `S-NNN` 형식, Order는 `ORD-YYYYMMDD-NNNN` 형식
