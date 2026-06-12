#include "OrderRepository.h"
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

OrderRepository::OrderRepository(const std::string& filePath)
    : filePath_(filePath) {}

std::string OrderRepository::generateOrderId() const {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    struct tm tm_buf {};
#ifdef _WIN32
    localtime_s(&tm_buf, &t);
#else
    localtime_r(&t, &tm_buf);
#endif
    char datePart[16];
    std::strftime(datePart, sizeof(datePart), "%Y%m%d", &tm_buf);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "ORD-%s-%04d", datePart, nextSeq_);
    return buf;
}

std::string OrderRepository::currentTimestamp() const {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    struct tm tm_buf {};
#ifdef _WIN32
    localtime_s(&tm_buf, &t);
#else
    localtime_r(&t, &tm_buf);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", &tm_buf);
    return buf;
}

void OrderRepository::ensureDirectory() const {
    fs::path p(filePath_);
    if (p.has_parent_path())
        fs::create_directories(p.parent_path());
}

bool OrderRepository::writeFile(const std::string& content) const {
    ensureDirectory();
    const std::string tmpPath = filePath_ + ".tmp";
    {
        std::ofstream ofs(tmpPath);
        if (!ofs) return false;
        ofs << content;
    }
    std::error_code ec;
    fs::rename(tmpPath, filePath_, ec);
    return !ec;
}

bool OrderRepository::save(Order& order) {
    if (order.orderId.empty()) {
        order.orderId  = generateOrderId();
        order.createdAt = currentTimestamp();
        ++nextSeq_;
    }
    store_[order.orderId] = order;
    return true;
}

std::optional<Order> OrderRepository::findById(const std::string& id) const {
    const auto it = store_.find(id);
    if (it == store_.end()) return std::nullopt;
    return it->second;
}

std::vector<Order> OrderRepository::findAll() const {
    std::vector<Order> result;
    result.reserve(store_.size());
    for (const auto& [k, v] : store_)
        result.push_back(v);
    return result;
}

bool OrderRepository::remove(const std::string& id) {
    return store_.erase(id) > 0;
}

bool OrderRepository::load() {
    std::ifstream ifs(filePath_);
    if (!ifs) return true;
    try {
        nlohmann::json j;
        ifs >> j;
        store_.clear();
        for (const auto& item : j.value("orders", nlohmann::json::array())) {
            Order o = item.get<Order>();
            store_[o.orderId] = o;
        }
        nextSeq_ = j.value("nextSeq", 1);
    } catch (...) {
        return false;
    }
    return true;
}

bool OrderRepository::persist() {
    nlohmann::json j;
    j["nextSeq"] = nextSeq_;
    j["orders"]  = nlohmann::json::array();
    for (const auto& [k, v] : store_)
        j["orders"].push_back(v);
    return writeFile(j.dump(2));
}

std::vector<Order> OrderRepository::findByStatus(OrderStatus status) const {
    std::vector<Order> result;
    for (const auto& [k, o] : store_)
        if (o.status == status) result.push_back(o);
    return result;
}

std::vector<Order> OrderRepository::findBySampleId(const std::string& sampleId) const {
    std::vector<Order> result;
    for (const auto& [k, o] : store_)
        if (o.sampleId == sampleId) result.push_back(o);
    return result;
}
