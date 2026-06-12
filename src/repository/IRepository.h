#pragma once
#include <optional>
#include <string>
#include <vector>

template<typename T>
class IRepository {
public:
    virtual ~IRepository() = default;

    // ID가 비어 있으면 자동 부여 후 삽입, 있으면 업데이트
    virtual bool save(T& entity) = 0;
    virtual std::optional<T> findById(const std::string& id) const = 0;
    virtual std::vector<T> findAll() const = 0;
    virtual bool remove(const std::string& id) = 0;

    virtual bool load() = 0;      // 파일 → 메모리
    virtual bool flush() = 0;      // 메모리 → 파일
};
