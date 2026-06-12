#include <filesystem>
#include <gtest/gtest.h>
#include "repository/OrderRepository.h"

namespace fs = std::filesystem;

class OrderRepositoryTest : public ::testing::Test {
protected:
    const std::string testFile = "test_tmp/orders_test.json";

    void SetUp() override {
        fs::create_directories("test_tmp");
        fs::remove(testFile);
    }

    void TearDown() override {
        fs::remove(testFile);
    }

    Order makeOrder(const std::string& sampleId,
                    const std::string& customer,
                    int qty,
                    OrderStatus status = OrderStatus::RESERVED) {
        Order o;
        o.sampleId     = sampleId;
        o.customerName = customer;
        o.quantity     = qty;
        o.status       = status;
        return o;
    }
};

TEST_F(OrderRepositoryTest, AutoOrderIdGeneration) {
    OrderRepository repo(testFile);
    repo.load();

    Order o = makeOrder("S-001", "고객A", 100);
    EXPECT_TRUE(o.orderId.empty());
    repo.save(o);
    EXPECT_FALSE(o.orderId.empty());
    // ORD-YYYYMMDD-NNNN 형식 확인
    EXPECT_EQ(0u, o.orderId.find("ORD-"));
    EXPECT_FALSE(o.createdAt.empty());
}

TEST_F(OrderRepositoryTest, SaveAndFindById) {
    OrderRepository repo(testFile);
    repo.load();

    Order o = makeOrder("S-002", "고객B", 200, OrderStatus::RESERVED);
    repo.save(o);

    const auto found = repo.findById(o.orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ("S-002",   found->sampleId);
    EXPECT_EQ("고객B",   found->customerName);
    EXPECT_EQ(200,       found->quantity);
    EXPECT_EQ(OrderStatus::RESERVED, found->status);
}

TEST_F(OrderRepositoryTest, FindByIdNotExists) {
    OrderRepository repo(testFile);
    repo.load();
    EXPECT_FALSE(repo.findById("ORD-99999999-0001").has_value());
}

TEST_F(OrderRepositoryTest, FindAll) {
    OrderRepository repo(testFile);
    repo.load();

    repo.save(makeOrder("S-001", "A", 10));
    repo.save(makeOrder("S-002", "B", 20));
    repo.save(makeOrder("S-003", "C", 30));

    EXPECT_EQ(3u, repo.findAll().size());
}

TEST_F(OrderRepositoryTest, UpdateOrderStatus) {
    OrderRepository repo(testFile);
    repo.load();

    Order o = makeOrder("S-001", "고객A", 100);
    repo.save(o);

    o.status = OrderStatus::CONFIRMED;
    repo.save(o);

    const auto found = repo.findById(o.orderId);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(OrderStatus::CONFIRMED, found->status);
    EXPECT_EQ(1u, repo.findAll().size());  // 새로 추가되지 않음
}

TEST_F(OrderRepositoryTest, RemoveOrder) {
    OrderRepository repo(testFile);
    repo.load();

    Order o = makeOrder("S-001", "고객A", 100);
    repo.save(o);
    EXPECT_EQ(1u, repo.findAll().size());

    EXPECT_TRUE(repo.remove(o.orderId));
    EXPECT_EQ(0u, repo.findAll().size());
}

TEST_F(OrderRepositoryTest, RemoveNonExistent) {
    OrderRepository repo(testFile);
    repo.load();
    EXPECT_FALSE(repo.remove("ORD-99999999-9999"));
}

TEST_F(OrderRepositoryTest, FindByStatus) {
    OrderRepository repo(testFile);
    repo.load();

    repo.save(makeOrder("S-001", "A", 10, OrderStatus::RESERVED));
    repo.save(makeOrder("S-002", "B", 20, OrderStatus::CONFIRMED));
    repo.save(makeOrder("S-003", "C", 30, OrderStatus::RESERVED));
    repo.save(makeOrder("S-004", "D", 40, OrderStatus::PRODUCING));

    EXPECT_EQ(2u, repo.findByStatus(OrderStatus::RESERVED).size());
    EXPECT_EQ(1u, repo.findByStatus(OrderStatus::CONFIRMED).size());
    EXPECT_EQ(1u, repo.findByStatus(OrderStatus::PRODUCING).size());
    EXPECT_EQ(0u, repo.findByStatus(OrderStatus::RELEASED).size());
}

TEST_F(OrderRepositoryTest, FindBySampleId) {
    OrderRepository repo(testFile);
    repo.load();

    repo.save(makeOrder("S-001", "A", 10));
    repo.save(makeOrder("S-001", "B", 20));
    repo.save(makeOrder("S-002", "C", 30));

    EXPECT_EQ(2u, repo.findBySampleId("S-001").size());
    EXPECT_EQ(1u, repo.findBySampleId("S-002").size());
    EXPECT_EQ(0u, repo.findBySampleId("S-999").size());
}

TEST_F(OrderRepositoryTest, PersistenceAcrossReload) {
    std::string savedId;
    {
        OrderRepository repo(testFile);
        repo.load();
        Order o = makeOrder("S-001", "삼성전자", 200, OrderStatus::RESERVED);
        repo.save(o);
        savedId = o.orderId;
        EXPECT_TRUE(repo.persist());
    }
    {
        OrderRepository repo(testFile);
        EXPECT_TRUE(repo.load());
        const auto found = repo.findById(savedId);
        ASSERT_TRUE(found.has_value());
        EXPECT_EQ("S-001",          found->sampleId);
        EXPECT_EQ("삼성전자",        found->customerName);
        EXPECT_EQ(200,              found->quantity);
        EXPECT_EQ(OrderStatus::RESERVED, found->status);
        EXPECT_FALSE(found->createdAt.empty());
    }
}

TEST_F(OrderRepositoryTest, PersistencePreservesStatusChange) {
    std::string savedId;
    {
        OrderRepository repo(testFile);
        repo.load();
        Order o = makeOrder("S-001", "고객A", 100);
        repo.save(o);
        savedId = o.orderId;

        o.status = OrderStatus::CONFIRMED;
        repo.save(o);
        repo.persist();
    }
    {
        OrderRepository repo(testFile);
        repo.load();
        const auto found = repo.findById(savedId);
        ASSERT_TRUE(found.has_value());
        EXPECT_EQ(OrderStatus::CONFIRMED, found->status);
    }
}

TEST_F(OrderRepositoryTest, LoadFromNonExistentFileIsOk) {
    OrderRepository repo("test_tmp/nonexistent_orders.json");
    EXPECT_TRUE(repo.load());
    EXPECT_EQ(0u, repo.findAll().size());
}

TEST_F(OrderRepositoryTest, RejectedOrderExcludedFromReservedList) {
    OrderRepository repo(testFile);
    repo.load();

    repo.save(makeOrder("S-001", "A", 10, OrderStatus::RESERVED));
    repo.save(makeOrder("S-002", "B", 20, OrderStatus::REJECTED));

    EXPECT_EQ(1u, repo.findByStatus(OrderStatus::RESERVED).size());
    EXPECT_EQ(1u, repo.findByStatus(OrderStatus::REJECTED).size());
}
