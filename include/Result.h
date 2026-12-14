#ifndef RESULT_H
#define RESULT_H

#include <cstdint>
#include <string>
#include <vector>
#include <memory>
#include <utility>
#include <iterator>
#include "ResultRow.h"

namespace LazyOrm {

enum QueryState : unsigned int {
    UndefinedQuery,
    QuerySuccess,
    QueryFailed,
    QueryExecuting,
    NoResultQuery
};

class ResultRow;

class Result : public std::vector<ResultRow>
{
private:
    using Base = std::vector<ResultRow>;
    QueryState mQueryState = UndefinedQuery;
    std::string mErrorMessage;
    size_t mAffectedRows = 0;
    unsigned long long mInsertId=0;
    std::shared_ptr<std::vector<std::string>> mColumnNamesPtr = std::make_shared<std::vector<std::string>>();
    const int findColumnIndex(const std::string &name) const;
    bool mHasSchema = false;
    void attachColumnNames(ResultRow &row) const;

public:
    using std::vector<ResultRow>::vector;
    using std::vector<ResultRow>::operator[];
    using std::vector<ResultRow>::at;

    Result() = default;
    Result(const Result &) = default;
    Result &operator=(const Result &other);
    Result(Result &&other);
    Result &operator=(Result &&other);
    using Base::swap;
    void swap(Result &other) noexcept;
    void resize(size_t count);
    void resize(size_t count, const ResultRow &row);

    std::string toString() const;
    std::string toIndentedString() const;
    bool hasError() const;
    void setError(std::string errorMessage);
    size_t affectedRows() const;
    void setAffectedRows(size_t affectedRows);
    std::vector<std::string> columnNames() const;
    std::string columnName(size_t index) const;
    size_t columnsSize() const;
    unsigned long long insertId() const;
    void setInsertId(unsigned long long insertId);
    void setColumnNames(const std::vector<std::string> &columnNames);
    void setColumnNames(std::shared_ptr<std::vector<std::string>> columnNamesPtr);
    std::string errorMessage() const;

    ResultRow value(unsigned long long index);

// reimplementations
    void push_back(const ResultRow &value);
    std::vector<ResultRow>::iterator insert(const_iterator position, const ResultRow &value);
    std::vector<ResultRow>::iterator insert(const_iterator position, size_t count, const ResultRow &value);
    void assign(size_t count, const ResultRow &value);
    // rvalue
    void push_back(ResultRow &&value);
    std::vector<ResultRow>::iterator insert(const_iterator position, ResultRow &&value);

    // range / initializer_list
    template<std::input_iterator InputIt>
    std::vector<ResultRow>::iterator insert(const_iterator position, InputIt first, InputIt last);

    std::vector<ResultRow>::iterator insert(const_iterator position, std::initializer_list<ResultRow> ilist);

    template<std::input_iterator InputIt>
    void assign(InputIt first, InputIt last);

    void assign(std::initializer_list<ResultRow> ilist);

    // emplace
    template<class... Args>
    ResultRow& emplace_back(Args&&... args);

    template<class... Args>
    std::vector<ResultRow>::iterator emplace(const_iterator position, Args&&... args);

    ResultRow& operator[](size_t index);

    const ResultRow& operator[](size_t index) const;

    ResultRow& at(size_t index);

    const ResultRow& at(size_t index) const;

    QueryState queryState() const;
    void setQueryState(QueryState newQueryState);
};

template<std::input_iterator InputIt>
std::vector<ResultRow>::iterator Result::insert(const_iterator position, InputIt first, InputIt last)
{
    std::vector<ResultRow> rows(first, last);
    for (auto &row : rows) attachColumnNames(row);
    return Base::insert(position, rows.begin(), rows.end());
}

template<std::input_iterator InputIt>
void Result::assign(InputIt first, InputIt last)
{
    std::vector<ResultRow> rows(first, last);
    for (auto &row : rows) attachColumnNames(row);
    Base::swap(rows);
}

template<class... Args>
ResultRow &Result::emplace_back(Args&&... args)
{
    ResultRow row(std::forward<Args>(args)...);
    attachColumnNames(row);
    return Base::emplace_back(std::move(row));
}

template<class... Args>
std::vector<ResultRow>::iterator Result::emplace(const_iterator position, Args&&... args)
{
    ResultRow row(std::forward<Args>(args)...);
    attachColumnNames(row);
    return Base::emplace(position, std::move(row));
}

}

#endif // RESULT_H
