# PRD.md — PoC-2: 데이터 영속성 처리

## 1. 목적

반도체 시료 생산주문관리 시스템에서 사용할 두 가지 핵심 데이터(시료, 주문)를
**JSON 파일**로 영속화하는 Repository 계층을 검증한다.

검증 완료 후 이 구조를 SampleOrderSystem 본 프로젝트에 그대로 이식한다.

---

## 2. 데이터 모델

### 2-1. Sample (시료)

| 필드 | 타입 | 설명 | 예시 |
|---|---|---|---|
| `id` | string | 고유 식별자, 자동 생성 | `"S-001"` |
| `name` | string | 시료 이름 | `"실리콘 웨이퍼-8인치"` |
| `avgProductionTime` | double | 평균 생산시간 (min/ea) | `0.5` |
| `yield` | double | 수율 (0.0 ~ 1.0) | `0.92` |
| `stock` | int | 현재 재고 수량 (ea) | `480` |

**JSON 예시 (`data/samples.json`)**
```json
{
  "samples": [
    {
      "id": "S-001",
      "name": "실리콘 웨이퍼-8인치",
      "avgProductionTime": 0.5,
      "yield": 0.92,
      "stock": 480
    },
    {
      "id": "S-002",
      "name": "GaN 에피택셀-4인치",
      "avgProductionTime": 0.3,
      "yield": 0.78,
      "stock": 220
    }
  ],
  "nextId": 3
}
```

### 2-2. Order (주문)

| 필드 | 타입 | 설명 | 예시 |
|---|---|---|---|
| `orderId` | string | 주문 번호, 자동 생성 | `"ORD-20260612-0001"` |
| `sampleId` | string | 주문한 시료 ID | `"S-001"` |
| `customerName` | string | 고객명 | `"삼성전자 파운드리"` |
| `quantity` | int | 주문 수량 (ea) | `200` |
| `status` | string (enum) | 주문 상태 | `"RESERVED"` |
| `createdAt` | string | 주문 생성 일시 (ISO8601) | `"2026-06-12T09:32:15"` |

**주문 상태 (`OrderStatus`)**

| 값 | 의미 |
|---|---|
| `RESERVED` | 주문 접수 |
| `REJECTED` | 주문 거절 |
| `PRODUCING` | 승인 완료, 재고 부족으로 생산 중 |
| `CONFIRMED` | 승인 완료, 출고 대기 |
| `RELEASED` | 출고 완료 |

**JSON 예시 (`data/orders.json`)**
```json
{
  "orders": [
    {
      "orderId": "ORD-20260612-0001",
      "sampleId": "S-001",
      "customerName": "삼성전자 파운드리",
      "quantity": 200,
      "status": "RESERVED",
      "createdAt": "2026-06-12T09:32:15"
    }
  ],
  "nextSeq": 2
}
```

---

## 3. 인터페이스 명세

### 3-1. `IRepository<T>` (공통 CRUD 인터페이스)

```cpp
template<typename T>
class IRepository {
public:
    virtual ~IRepository() = default;

    virtual bool   save(T& entity)                  = 0;  // Create / Update (신규 시 entity.id 자동 부여)
    virtual std::optional<T> findById(const std::string& id) const = 0;  // Read
    virtual std::vector<T>   findAll() const        = 0;  // Read All
    virtual bool   remove(const std::string& id)   = 0;  // Delete
    virtual bool   load()                           = 0;  // 파일 → 메모리
    virtual bool   flush()                        = 0;  // 메모리 → 파일
};
```

### 3-2. `SampleRepository`

| 메서드 | 설명 |
|---|---|
| `save(Sample)` | 신규면 ID 자동 부여 후 추가, 기존 ID면 업데이트 |
| `findById(id)` | ID로 시료 조회, 없으면 `std::nullopt` |
| `findAll()` | 전체 시료 목록 반환 |
| `findByName(name)` | 이름 부분 일치 검색 |
| `updateStock(id, delta)` | 재고 증감 처리 (음수 가능, 0 미만 방지) |
| `remove(id)` | 시료 삭제 |
| `load()` | `data/samples.json` 읽기 |
| `flush()` | `data/samples.json` 쓰기 |

### 3-3. `OrderRepository`

| 메서드 | 설명 |
|---|---|
| `save(Order)` | 신규면 orderId 자동 생성 후 추가, 기존이면 업데이트 |
| `findById(orderId)` | 주문번호로 조회 |
| `findAll()` | 전체 주문 목록 반환 |
| `findByStatus(status)` | 상태별 주문 필터링 |
| `findBySampleId(sampleId)` | 특정 시료의 주문 목록 |
| `remove(orderId)` | 주문 삭제 |
| `load()` | `data/orders.json` 읽기 |
| `flush()` | `data/orders.json` 쓰기 |

---

## 4. ID 생성 규칙

| 대상 | 형식 | 예시 |
|---|---|---|
| Sample ID | `S-NNN` (3자리, 0패딩) | `S-001`, `S-012` |
| Order ID | `ORD-YYYYMMDD-NNNN` (날짜별 4자리 시퀀스) | `ORD-20260612-0001` |

---

## 5. 파일 I/O 규칙

- 파일 경로: 실행 파일 기준 `./data/` 디렉터리
- 파일 없을 경우: `load()` 시 빈 상태로 초기화 (에러 아님)
- 저장 방식: 임시 파일(`.tmp`)에 먼저 쓴 뒤 교체 → 쓰기 실패 시 기존 파일 보존
- 인코딩: UTF-8

---

## 6. 테스트 요구사항 (Google Test)

### SampleRepository 테스트

| 테스트 케이스 | 검증 내용 |
|---|---|
| `SaveAndLoadSample` | 시료 저장 후 재로드 시 동일 데이터 확인 |
| `AutoIdGeneration` | save() 시 ID가 자동 부여되는지 확인 |
| `FindByIdExists` | 존재하는 ID 조회 성공 |
| `FindByIdNotExists` | 없는 ID 조회 시 nullopt 반환 |
| `FindByNamePartial` | 부분 이름 검색 |
| `UpdateStock` | 재고 증감 후 값 확인 |
| `UpdateStockBelowZero` | 재고가 0 미만이 되지 않는지 확인 |
| `DeleteSample` | 삭제 후 findAll() 결과에서 제거 확인 |
| `PersistenceAcrossReload` | flush() → 새 Repository 인스턴스 load() → 데이터 동일 |

### OrderRepository 테스트

| 테스트 케이스 | 검증 내용 |
|---|---|
| `SaveAndLoadOrder` | 주문 저장 후 재로드 시 동일 데이터 확인 |
| `AutoOrderIdGeneration` | orderId 자동 생성 형식 확인 |
| `FindByStatus` | 상태별 필터링 |
| `UpdateOrderStatus` | 상태 변경 후 저장·재로드 |
| `PersistenceAcrossReload` | flush() → 새 인스턴스 load() → 데이터 동일 |

---

## 7. main.cpp 데모 시나리오

PoC가 동작함을 콘솔에서 직접 보여주는 데모 흐름:

```
[DataPersistence PoC - 데이터 영속성 검증]

1. 시료 등록 (Create)
   → S-001: 실리콘 웨이퍼-8인치 등록
   → S-002: GaN 에피택셀-4인치 등록

2. 파일 저장 (Persist)
   → data/samples.json 저장 완료

3. 새 Repository 인스턴스로 재로드 (Persistence 검증)
   → load() 호출
   → 시료 2건 확인 ✓

4. 주문 등록 (Create Order)
   → ORD-20260612-0001: 삼성전자 파운드리, S-001, 200ea → RESERVED

5. 주문 상태 변경 (Update)
   → RESERVED → CONFIRMED

6. 데이터 삭제 (Delete)
   → S-002 삭제 후 목록 1건 확인

7. 최종 flush() → 재로드 확인
```

---

## 8. 완료 기준 (Definition of Done)

- [x] `SampleRepository` CRUD + JSON flush/load 동작
- [x] `OrderRepository` CRUD + JSON flush/load 동작
- [x] 프로그램 재시작 후에도 데이터 유지 확인 (main.cpp 데모)
- [x] Google Test 전체 통과 (30/30)
- [x] `data/*.json` 파일 형식이 명세와 일치
- [x] CLAUDE.md / PRD.md 최신 상태 유지
