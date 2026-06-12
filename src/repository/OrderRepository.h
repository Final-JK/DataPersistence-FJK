#pragma once
#include "IRepository.h"
#include "../model/Order.h"
#include <map>
#include <string>

class OrderRepository : public IRepository<Order> {
public:
    explicit OrderRepository(const std::string& filePath = "data/orders.json");

    bool save(Order& order) override;
    std::optional<Order> findById(const std::string& id) const override;
    std::vector<Order> findAll() const override;
    bool remove(const std::string& id) override;
    bool load() override;
    bool persist() override;

    std::vector<Order> findByStatus(OrderStatus status) const;
    std::vector<Order> findBySampleId(const std::string& sampleId) const;

private:
    std::string filePath_;
    std::map<std::string, Order> store_;
    int nextSeq_{1};

    std::string generateOrderId() const;
    std::string currentTimestamp() const;
    bool writeFile(const std::string& content) const;
    void ensureDirectory() const;
};
