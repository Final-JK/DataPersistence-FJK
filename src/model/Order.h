#pragma once
#include <string>
#include <nlohmann/json.hpp>

enum class OrderStatus {
    RESERVED,
    REJECTED,
    PRODUCING,
    CONFIRMED,
    RELEASED
};

std::string toString(OrderStatus status);
OrderStatus orderStatusFromString(const std::string& str);

struct Order {
    std::string orderId;
    std::string sampleId;
    std::string customerName;
    int quantity{0};
    OrderStatus status{OrderStatus::RESERVED};
    std::string createdAt;
};

void to_json(nlohmann::json& j, const Order& o);
void from_json(const nlohmann::json& j, Order& o);
