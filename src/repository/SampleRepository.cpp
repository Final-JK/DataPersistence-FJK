#include "SampleRepository.h"
#include <algorithm>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

SampleRepository::SampleRepository(const std::string& filePath)
    : filePath_(filePath) {}

std::string SampleRepository::generateId() const {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "S-%03d", nextId_);
    return buf;
}

void SampleRepository::ensureDirectory() const {
    fs::path p(filePath_);
    if (p.has_parent_path())
        fs::create_directories(p.parent_path());
}

bool SampleRepository::writeFile(const std::string& content) const {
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

bool SampleRepository::save(Sample& sample) {
    if (sample.id.empty()) {
        while (store_.count(generateId())) ++nextId_;
        sample.id = generateId();
        ++nextId_;
    }
    store_[sample.id] = sample;
    return true;
}

std::optional<Sample> SampleRepository::findById(const std::string& id) const {
    const auto it = store_.find(id);
    if (it == store_.end()) return std::nullopt;
    return it->second;
}

std::vector<Sample> SampleRepository::findAll() const {
    std::vector<Sample> result;
    result.reserve(store_.size());
    for (const auto& [k, v] : store_)
        result.push_back(v);
    return result;
}

bool SampleRepository::remove(const std::string& id) {
    return store_.erase(id) > 0;
}

bool SampleRepository::load() {
    std::ifstream ifs(filePath_);
    if (!ifs) return true;  // 파일 없음 = 정상 초기 상태
    try {
        nlohmann::json j;
        ifs >> j;
        store_.clear();
        for (const auto& item : j.value("samples", nlohmann::json::array())) {
            Sample s = item.get<Sample>();
            store_[s.id] = s;
        }
        nextId_ = j.value("nextId", 1);
    } catch (...) {
        return false;
    }
    return true;
}

bool SampleRepository::persist() {
    nlohmann::json j;
    j["nextId"]  = nextId_;
    j["samples"] = nlohmann::json::array();
    for (const auto& [k, v] : store_)
        j["samples"].push_back(v);
    return writeFile(j.dump(2));
}

std::vector<Sample> SampleRepository::findByName(const std::string& keyword) const {
    std::string kw = keyword;
    std::transform(kw.begin(), kw.end(), kw.begin(), ::tolower);

    std::vector<Sample> result;
    for (const auto& [k, s] : store_) {
        std::string name = s.name;
        std::transform(name.begin(), name.end(), name.begin(), ::tolower);
        if (name.find(kw) != std::string::npos)
            result.push_back(s);
    }
    return result;
}

bool SampleRepository::updateStock(const std::string& id, int delta) {
    const auto it = store_.find(id);
    if (it == store_.end()) return false;
    const int updated = it->second.stock + delta;
    it->second.stock = (updated < 0) ? 0 : updated;
    return true;
}
