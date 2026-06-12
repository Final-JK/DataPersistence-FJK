#include "Order.h"
#include <stdexcept>

std::string toString(OrderStatus status) {
    switch (status) {
        case OrderStatus::RESERVED:  return "RESERVED";
        case OrderStatus::REJECTED:  return "REJECTED";
        case OrderStatus::PRODUCING: return "PRODUCING";
        case OrderStatus::CONFIRMED: return "CONFIRMED";
        case OrderStatus::RELEASED:  return "RELEASED";
    }
    return "UNKNOWN";
}

OrderStatus orderStatusFromString(const std::string& str) {
    if (str == "RESERVED")  return OrderStatus::RESERVED;
    if (str == "REJECTED")  return OrderStatus::REJECTED;
    if (str == "PRODUCING") return OrderStatus::PRODUCING;
    if (str == "CONFIRMED") return OrderStatus::CONFIRMED;
    if (str == "RELEASED")  return OrderStatus::RELEASED;
    throw std::invalid_argument("Unknown OrderStatus: " + str);
}

void to_json(nlohmann::json& j, const Order& o) {
    j = {
        {"orderId",      o.orderId},
        {"sampleId",     o.sampleId},
        {"customerName", o.customerName},
        {"quantity",     o.quantity},
        {"status",       toString(o.status)},
        {"createdAt",    o.createdAt}
    };
}

void from_json(const nlohmann::json& j, Order& o) {
    o.orderId       = j.value("orderId",      "");
    o.sampleId      = j.value("sampleId",     "");
    o.customerName  = j.value("customerName", "");
    o.quantity      = j.value("quantity",     0);
    o.status        = orderStatusFromString(j.value("status", "RESERVED"));
    o.createdAt     = j.value("createdAt",    "");
}
