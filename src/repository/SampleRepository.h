#pragma once
#include "IRepository.h"
#include "../model/Sample.h"
#include <map>
#include <string>

class SampleRepository : public IRepository<Sample> {
public:
    explicit SampleRepository(const std::string& filePath = "data/samples.json");

    bool save(Sample& sample) override;
    std::optional<Sample> findById(const std::string& id) const override;
    std::vector<Sample> findAll() const override;
    bool remove(const std::string& id) override;
    bool load() override;
    bool persist() override;

    std::vector<Sample> findByName(const std::string& keyword) const;
    bool updateStock(const std::string& id, int delta);

private:
    std::string filePath_;
    std::map<std::string, Sample> store_;
    int nextId_{1};

    std::string generateId() const;
    bool writeFile(const std::string& content) const;
    void ensureDirectory() const;
};
