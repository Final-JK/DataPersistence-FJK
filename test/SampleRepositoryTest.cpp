#include <filesystem>
#include <gtest/gtest.h>
#include "repository/SampleRepository.h"

namespace fs = std::filesystem;

class SampleRepositoryTest : public ::testing::Test {
protected:
    const std::string testFile = "test_tmp/samples_test.json";

    void SetUp() override {
        fs::create_directories("test_tmp");
        fs::remove(testFile);
    }

    void TearDown() override {
        fs::remove(testFile);
    }

    Sample makeSample(const std::string& name, double apt, double yield, int stock) {
        Sample s;
        s.name = name;
        s.avgProductionTime = apt;
        s.yield = yield;
        s.stock = stock;
        return s;
    }
};

TEST_F(SampleRepositoryTest, AutoIdGeneration) {
    SampleRepository repo(testFile);
    repo.load();

    Sample s = makeSample("웨이퍼-A", 0.5, 0.9, 100);
    EXPECT_TRUE(s.id.empty());
    repo.save(s);
    EXPECT_FALSE(s.id.empty());
    EXPECT_EQ("S-001", s.id);
}

TEST_F(SampleRepositoryTest, SaveAndFindById) {
    SampleRepository repo(testFile);
    repo.load();

    Sample s = makeSample("웨이퍼-B", 0.3, 0.85, 50);
    repo.save(s);

    const auto found = repo.findById(s.id);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ("웨이퍼-B", found->name);
    EXPECT_DOUBLE_EQ(0.3, found->avgProductionTime);
    EXPECT_DOUBLE_EQ(0.85, found->yield);
    EXPECT_EQ(50, found->stock);
}

TEST_F(SampleRepositoryTest, FindByIdNotExists) {
    SampleRepository repo(testFile);
    repo.load();

    const auto result = repo.findById("S-999");
    EXPECT_FALSE(result.has_value());
}

TEST_F(SampleRepositoryTest, FindAll) {
    SampleRepository repo(testFile);
    repo.load();

    repo.save(makeSample("A", 0.1, 0.9, 10));
    repo.save(makeSample("B", 0.2, 0.8, 20));
    repo.save(makeSample("C", 0.3, 0.7, 30));

    EXPECT_EQ(3u, repo.findAll().size());
}

TEST_F(SampleRepositoryTest, UpdateExistingById) {
    SampleRepository repo(testFile);
    repo.load();

    Sample s = makeSample("초기명", 0.5, 0.9, 100);
    repo.save(s);

    s.name = "변경명";
    s.stock = 999;
    repo.save(s);

    const auto found = repo.findById(s.id);
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ("변경명", found->name);
    EXPECT_EQ(999, found->stock);
    EXPECT_EQ(1u, repo.findAll().size());  // 새로 추가되지 않음
}

TEST_F(SampleRepositoryTest, RemoveSample) {
    SampleRepository repo(testFile);
    repo.load();

    Sample s = makeSample("삭제대상", 0.5, 0.9, 100);
    repo.save(s);
    EXPECT_EQ(1u, repo.findAll().size());

    EXPECT_TRUE(repo.remove(s.id));
    EXPECT_EQ(0u, repo.findAll().size());
    EXPECT_FALSE(repo.findById(s.id).has_value());
}

TEST_F(SampleRepositoryTest, RemoveNonExistent) {
    SampleRepository repo(testFile);
    repo.load();
    EXPECT_FALSE(repo.remove("S-999"));
}

TEST_F(SampleRepositoryTest, FindByNamePartialMatch) {
    SampleRepository repo(testFile);
    repo.load();

    repo.save(makeSample("실리콘 웨이퍼-8인치", 0.5, 0.92, 480));
    repo.save(makeSample("GaN 에피택셀-4인치", 0.3, 0.78, 220));
    repo.save(makeSample("SiC 파워기판-6인치", 0.8, 0.92, 30));

    const auto result = repo.findByName("웨이퍼");
    ASSERT_EQ(1u, result.size());
    EXPECT_EQ("실리콘 웨이퍼-8인치", result[0].name);
}

TEST_F(SampleRepositoryTest, FindByNameCaseInsensitive) {
    SampleRepository repo(testFile);
    repo.load();

    repo.save(makeSample("Silicon Wafer", 0.5, 0.9, 100));

    EXPECT_EQ(1u, repo.findByName("silicon").size());
    EXPECT_EQ(1u, repo.findByName("WAFER").size());
    EXPECT_EQ(1u, repo.findByName("wafer").size());
}

TEST_F(SampleRepositoryTest, UpdateStockAdd) {
    SampleRepository repo(testFile);
    repo.load();

    Sample s = makeSample("재고테스트", 0.5, 0.9, 100);
    repo.save(s);

    EXPECT_TRUE(repo.updateStock(s.id, 50));
    EXPECT_EQ(150, repo.findById(s.id)->stock);
}

TEST_F(SampleRepositoryTest, UpdateStockSubtract) {
    SampleRepository repo(testFile);
    repo.load();

    Sample s = makeSample("재고테스트", 0.5, 0.9, 100);
    repo.save(s);

    EXPECT_TRUE(repo.updateStock(s.id, -30));
    EXPECT_EQ(70, repo.findById(s.id)->stock);
}

TEST_F(SampleRepositoryTest, UpdateStockDoesNotGoBelowZero) {
    SampleRepository repo(testFile);
    repo.load();

    Sample s = makeSample("재고테스트", 0.5, 0.9, 10);
    repo.save(s);

    EXPECT_TRUE(repo.updateStock(s.id, -999));
    EXPECT_EQ(0, repo.findById(s.id)->stock);
}

TEST_F(SampleRepositoryTest, UpdateStockNonExistent) {
    SampleRepository repo(testFile);
    repo.load();
    EXPECT_FALSE(repo.updateStock("S-999", 10));
}

TEST_F(SampleRepositoryTest, PersistenceAcrossReload) {
    // 1차 인스턴스: 저장 후 persist
    std::string savedId;
    {
        SampleRepository repo(testFile);
        repo.load();
        Sample s = makeSample("영속성 테스트", 0.6, 0.88, 300);
        repo.save(s);
        savedId = s.id;
        EXPECT_TRUE(repo.persist());
    }

    // 2차 인스턴스: 재로드 후 데이터 확인
    {
        SampleRepository repo(testFile);
        EXPECT_TRUE(repo.load());
        const auto found = repo.findById(savedId);
        ASSERT_TRUE(found.has_value());
        EXPECT_EQ("영속성 테스트", found->name);
        EXPECT_DOUBLE_EQ(0.6, found->avgProductionTime);
        EXPECT_DOUBLE_EQ(0.88, found->yield);
        EXPECT_EQ(300, found->stock);
    }
}

TEST_F(SampleRepositoryTest, PersistencePreservesMultipleItems) {
    {
        SampleRepository repo(testFile);
        repo.load();
        repo.save(makeSample("Alpha", 0.1, 0.9, 10));
        repo.save(makeSample("Beta",  0.2, 0.8, 20));
        repo.save(makeSample("Gamma", 0.3, 0.7, 30));
        repo.persist();
    }
    {
        SampleRepository repo(testFile);
        repo.load();
        EXPECT_EQ(3u, repo.findAll().size());
    }
}

TEST_F(SampleRepositoryTest, LoadFromNonExistentFileIsOk) {
    SampleRepository repo("test_tmp/nonexistent_samples.json");
    EXPECT_TRUE(repo.load());
    EXPECT_EQ(0u, repo.findAll().size());
}

TEST_F(SampleRepositoryTest, NextIdContinuesAfterReload) {
    {
        SampleRepository repo(testFile);
        repo.load();
        Sample s1 = makeSample("First", 0.5, 0.9, 100);
        repo.save(s1);
        EXPECT_EQ("S-001", s1.id);
        repo.persist();
    }
    {
        SampleRepository repo(testFile);
        repo.load();
        Sample s2 = makeSample("Second", 0.5, 0.9, 200);
        repo.save(s2);
        EXPECT_EQ("S-002", s2.id);  // 재로드 후 ID가 이어짐
    }
}
