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
    // Attaching a result's column schema is a metadata cache, including for
    // const row access. Values themselves are never modified by const access.
    mutable std::shared_ptr<std::vector<std::string>> mColumnNamesPtr = std::make_shared<std::vector<std::string>>();
    const int findColumnIndex(const std::string &name) const;

public:
    using std::unordered_map<uint,DbVariant>::unordered_map;
    ResultRow() = default;
    ResultRow(const ResultRow &) = default;
    ResultRow &operator=(const ResultRow &) = default;
    ResultRow(ResultRow &&other);
    ResultRow &operator=(ResultRow &&other);

    std::string toString() const;
    std::string toIndentedString() const;

    DbVariant value(const std::string key, const DbVariant dbVariant={}) const;
    void insert(const std::string key, const DbVariant dbVariant);
    DbVariant operator[](const std::string key) const;

    DbVariant at(unsigned long long columnIndex) const;
    DbVariant value(unsigned long long columnIndex) const;

    void setColumnNamesPtr(std::shared_ptr<std::vector<std::string> > newColumnNamesPtr);
};

}

#endif // RESULTROW_H
