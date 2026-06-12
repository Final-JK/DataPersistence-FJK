#pragma once
#include <string>
#include <nlohmann/json.hpp>

struct Sample {
    std::string id;
    std::string name;
    double avgProductionTime{0.0};  // min/ea
    double yield{0.0};              // 0.0 ~ 1.0
    int stock{0};                   // ea
};

void to_json(nlohmann::json& j, const Sample& s);
void from_json(const nlohmann::json& j, Sample& s);
