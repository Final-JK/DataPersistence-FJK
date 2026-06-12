#include <iostream>
#include <string>
#include "repository/SampleRepository.h"
#include "repository/OrderRepository.h"

static void printSamples(const std::vector<Sample>& samples) {
    for (const auto& s : samples)
        std::cout << "    " << s.id << " | " << s.name
                  << " | 재고: " << s.stock << "ea"
                  << " | 수율: " << s.yield
                  << " | 평균생산시간: " << s.avgProductionTime << "min\n";
}

static void printOrders(const std::vector<Order>& orders) {
    for (const auto& o : orders)
        std::cout << "    " << o.orderId
                  << " | " << o.customerName
                  << " | " << o.sampleId
                  << " | " << o.quantity << "ea"
                  << " | [" << toString(o.status) << "]\n";
}

int main() {
    std::cout << "=============================================\n";
    std::cout << "  DataPersistence PoC - 데이터 영속성 검증\n";
    std::cout << "=============================================\n\n";

    // ----------------------------------------------------------------
    // [1단계] 시료 등록 (Create)
    // ----------------------------------------------------------------
    std::cout << "[1단계] 시료 등록 (Create)\n";
    {
        SampleRepository repo;
        repo.load();

        Sample s1;
        s1.name = "실리콘 웨이퍼-8인치";
        s1.avgProductionTime = 0.5;
        s1.yield = 0.92;
        s1.stock = 480;
        repo.save(s1);
        std::cout << "  등록: " << s1.id << " - " << s1.name << "\n";

        Sample s2;
        s2.name = "GaN 에피택셀-4인치";
        s2.avgProductionTime = 0.3;
        s2.yield = 0.78;
        s2.stock = 220;
        repo.save(s2);
        std::cout << "  등록: " << s2.id << " - " << s2.name << "\n";

        repo.persist();
        std::cout << "  → data/samples.json 저장 완료\n\n";
    }

    // ----------------------------------------------------------------
    // [2단계] 새 인스턴스로 재로드 (Persistence 검증)
    // ----------------------------------------------------------------
    std::cout << "[2단계] 새 인스턴스로 재로드 (Persistence 검증)\n";
    {
        SampleRepository repo;
        repo.load();
        const auto samples = repo.findAll();
        std::cout << "  시료 " << samples.size() << "건 확인 ✓\n";
        printSamples(samples);
        std::cout << "\n";
    }

    // ----------------------------------------------------------------
    // [3단계] 재고 업데이트 (Update)
    // ----------------------------------------------------------------
    std::cout << "[3단계] 재고 업데이트 (Update)\n";
    {
        SampleRepository repo;
        repo.load();
        repo.updateStock("S-001", -100);
        const auto updated = repo.findById("S-001");
        std::cout << "  S-001 재고 -100ea → " << updated->stock << "ea\n";
        repo.persist();
        std::cout << "\n";
    }

    // ----------------------------------------------------------------
    // [4단계] 이름 검색 (Search)
    // ----------------------------------------------------------------
    std::cout << "[4단계] 이름 검색 (keyword: \"웨이퍼\")\n";
    {
        SampleRepository repo;
        repo.load();
        const auto found = repo.findByName("웨이퍼");
        std::cout << "  검색 결과 " << found.size() << "건:\n";
        printSamples(found);
        std::cout << "\n";
    }

    // ----------------------------------------------------------------
    // [5단계] 주문 등록 (Create Order)
    // ----------------------------------------------------------------
    std::cout << "[5단계] 주문 등록 (Create Order)\n";
    {
        OrderRepository repo;
        repo.load();

        Order o1;
        o1.sampleId = "S-001";
        o1.customerName = "삼성전자 파운드리";
        o1.quantity = 200;
        o1.status = OrderStatus::RESERVED;
        repo.save(o1);
        std::cout << "  등록: " << o1.orderId << " [" << toString(o1.status) << "]\n";

        Order o2;
        o2.sampleId = "S-002";
        o2.customerName = "SK하이닉스";
        o2.quantity = 150;
        o2.status = OrderStatus::RESERVED;
        repo.save(o2);
        std::cout << "  등록: " << o2.orderId << " [" << toString(o2.status) << "]\n";

        repo.persist();
        std::cout << "  → data/orders.json 저장 완료\n\n";
    }

    // ----------------------------------------------------------------
    // [6단계] 주문 상태 변경 (Update)
    // ----------------------------------------------------------------
    std::cout << "[6단계] 주문 상태 변경 (Update)\n";
    {
        OrderRepository repo;
        repo.load();

        auto orders = repo.findByStatus(OrderStatus::RESERVED);
        if (!orders.empty()) {
            orders[0].status = OrderStatus::CONFIRMED;
            repo.save(orders[0]);
            std::cout << "  " << orders[0].orderId
                      << ": RESERVED → CONFIRMED\n";
        }
        repo.persist();
        std::cout << "\n";
    }

    // ----------------------------------------------------------------
    // [7단계] 시료 삭제 (Delete)
    // ----------------------------------------------------------------
    std::cout << "[7단계] 시료 삭제 (Delete)\n";
    {
        SampleRepository repo;
        repo.load();
        repo.remove("S-002");
        repo.persist();
        std::cout << "  S-002 삭제 → 잔여 시료 "
                  << repo.findAll().size() << "건\n\n";
    }

    // ----------------------------------------------------------------
    // [8단계] 최종 persist → 재로드 확인
    // ----------------------------------------------------------------
    std::cout << "[8단계] 최종 재로드 확인\n";
    {
        SampleRepository sRepo;
        sRepo.load();
        OrderRepository oRepo;
        oRepo.load();

        std::cout << "  시료 " << sRepo.findAll().size() << "건:\n";
        printSamples(sRepo.findAll());
        std::cout << "  주문 " << oRepo.findAll().size() << "건:\n";
        printOrders(oRepo.findAll());
    }

    std::cout << "\n=============================================\n";
    std::cout << "  모든 영속성 검증 완료 ✓\n";
    std::cout << "=============================================\n";

    return 0;
}
