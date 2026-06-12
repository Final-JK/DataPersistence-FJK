#include "Sample.h"

void to_json(nlohmann::json& j, const Sample& s) {
    j = {
        {"id",                 s.id},
        {"name",               s.name},
        {"avgProductionTime",  s.avgProductionTime},
        {"yield",              s.yield},
        {"stock",              s.stock}
    };
}

void from_json(const nlohmann::json& j, Sample& s) {
    s.id                = j.value("id",                "");
    s.name              = j.value("name",              "");
    s.avgProductionTime = j.value("avgProductionTime", 0.0);
    s.yield             = j.value("yield",             0.0);
    s.stock             = j.value("stock",             0);
}
