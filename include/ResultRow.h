#ifndef RESULTROW_H
#define RESULTROW_H


#include "DbVariant.h"
#include <string>
#include <unordered_map>
#include <memory>

namespace LazyOrm {

class ResultRow : public std::unordered_map<uint,DbVariant>
{
private:
    friend class Result;
    using Base = std::unordered_map<uint, DbVariant>;
    std::shared_ptr<std::vector<std::string>> mColumnNamesPtr = std::make_shared<std::vector<std::string>>();
    size_t findColumnIndex(const std::string &name) const;

public:
    using std::unordered_map<uint,DbVariant>::unordered_map;
    ResultRow() = default;
    ResultRow(const ResultRow &) = default;
    ResultRow &operator=(const ResultRow &other);
    ResultRow(ResultRow &&other) noexcept;
    ResultRow &operator=(ResultRow &&other) noexcept;
    using Base::swap;
    void swap(ResultRow &other) noexcept;

    std::string toString() const;
    std::string toIndentedString() const;

    DbVariant value(const std::string key, const DbVariant dbVariant={}) const;
    void insert(const std::string key, DbVariant dbVariant);
    DbVariant operator[](const std::string key) const;

    DbVariant at(unsigned long long columnIndex) const;
    DbVariant value(unsigned long long columnIndex) const;

    void setColumnNamesPtr(std::shared_ptr<std::vector<std::string> > newColumnNamesPtr);
};

}

#endif // RESULTROW_H
