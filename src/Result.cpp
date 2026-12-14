#include "Result.h"
#include "ResultRow.h"
#include <algorithm>
#include <stdexcept>
#include <utility>

namespace LazyOrm {

Result::Result(Result &&other) : Result()
{
    swap(other);
}

Result &Result::operator=(const Result &other)
{
    if (this != &other) {
        Result replacement(other);
        swap(replacement);
    }
    return *this;
}

Result &Result::operator=(Result &&other)
{
    if (this != &other) {
        Result replacement(std::move(other));
        swap(replacement);
    }
    return *this;
}

void Result::swap(Result &other) noexcept
{
    Base::swap(other);
    std::swap(mQueryState, other.mQueryState);
    mErrorMessage.swap(other.mErrorMessage);
    std::swap(mAffectedRows, other.mAffectedRows);
    std::swap(mInsertId, other.mInsertId);
    mColumnNamesPtr.swap(other.mColumnNamesPtr);
    std::swap(mHasSchema, other.mHasSchema);
}

void Result::resize(size_t count)
{
    const auto oldSize = size();
    Base::resize(count);
    for (auto i = oldSize; i < count; ++i) attachColumnNames(Base::operator[](i));
}

void Result::resize(size_t count, const ResultRow &row)
{
    const auto oldSize = size();
    Base::resize(count, row);
    for (auto i = oldSize; i < count; ++i) attachColumnNames(Base::operator[](i));
}

void Result::attachColumnNames(ResultRow &row) const
{
    // A schema-less Result may contain self-describing standalone rows.
    if (mHasSchema) {
        row.mColumnNamesPtr = mColumnNamesPtr;
    }
}

std::string Result::errorMessage() const
{
    return mErrorMessage;
}

std::string Result::toString() const
{
    std::string retStr="[";
    bool first = true;
    for(const auto &value : *this){
        if (!first) {
            retStr.append(",");
        }
        first = false;
        retStr.append(value.toString());
    }
    retStr.append("]");
    return retStr;
}

std::string Result::toIndentedString() const
{
    std::string retStr="[";
    bool first = true;
    for(const auto &value : *this){
        if (!first) {
            retStr.append(",");
        }
        first = false;
        retStr.append(value.toIndentedString());
    }
    retStr.append("]");
    return retStr;
}

bool Result::hasError() const {
    return !mErrorMessage.empty();
}

void Result::setError(std::string errorMessage){
    mErrorMessage = errorMessage;
}

size_t Result::affectedRows() const {
    return mAffectedRows;
}

void Result::setAffectedRows(size_t affectedRows)
{
    mAffectedRows = affectedRows;
}

void Result::setColumnNames(const std::vector<std::string> &columnNames)
{
    setColumnNames(std::make_shared<std::vector<std::string>>(columnNames));
}

void Result::setColumnNames(std::shared_ptr<std::vector<std::string> > columnNamesPtr)
{
    if (!columnNamesPtr) {
        throw std::invalid_argument("Result column names must not be null");
    }
    mColumnNamesPtr = columnNamesPtr;
    mHasSchema = true;
    for (auto &row : *this) row.mColumnNamesPtr = mColumnNamesPtr;
}

std::vector<std::string> Result::columnNames() const{
    return *mColumnNamesPtr;
}

std::string Result::columnName(size_t index) const{
    if(mColumnNamesPtr->size()>index)
        return mColumnNamesPtr->at(index);
    return "";
}

size_t Result::columnsSize() const{
    return mColumnNamesPtr->size();
}

unsigned long long Result::insertId() const {
    return mInsertId;
}

void Result::setInsertId(unsigned long long insertId) {
    mInsertId = insertId;
}

ResultRow Result::value(unsigned long long index)
{
    if(index < Base::size()){
        return at(index);
    }

    ResultRow row;
    attachColumnNames(row);
    return row;
}

void Result::push_back(const ResultRow &value) {
    ResultRow row(value);
    attachColumnNames(row);
    Base::push_back(std::move(row));
}

void Result::push_back(ResultRow &&value) {
    // Attach only after vector growth succeeds, leaving the argument's schema
    // untouched if insertion fails.
    Base::push_back(std::move(value));
    attachColumnNames(Base::back());
}

std::vector<ResultRow>::iterator
Result::insert(const_iterator position, ResultRow &&value) {
    auto inserted = Base::insert(position, std::move(value));
    attachColumnNames(*inserted);
    return inserted;
}

std::vector<ResultRow>::iterator
Result::insert(const_iterator position, const ResultRow &value) {
    ResultRow row(value);
    attachColumnNames(row);
    return Base::insert(position, std::move(row));
}

std::vector<ResultRow>::iterator
Result::insert(const_iterator position, size_t count, const ResultRow &value) {
    ResultRow row(value);
    attachColumnNames(row);
    return Base::insert(position, count, row);
}

void Result::assign(size_t count, const ResultRow &value) {
    ResultRow row(value);
    attachColumnNames(row);
    Base replacement(count, row);
    Base::swap(replacement);
}

std::vector<ResultRow>::iterator
Result::insert(const_iterator position, std::initializer_list<ResultRow> ilist) {
    return insert(position, ilist.begin(), ilist.end());
}

void Result::assign(std::initializer_list<ResultRow> ilist) {
    assign(ilist.begin(), ilist.end());
}

const ResultRow &Result::operator[](size_t index) const {
    return Base::operator[](index);
}

ResultRow &Result::at(size_t index) {
    return Base::at(index);
}

const ResultRow &Result::at(size_t index) const {
    return Base::at(index);
}

ResultRow &Result::operator[](size_t index) {
    return Base::operator[](index);
}

QueryState Result::queryState() const
{
    return mQueryState;
}

void Result::setQueryState(QueryState newQueryState)
{
    mQueryState = newQueryState;
}

const int Result::findColumnIndex(const std::string &name) const
{
    const auto it= std::find(mColumnNamesPtr->begin(), mColumnNamesPtr->end(), name);
    if (it == mColumnNamesPtr->end()) {
        return -1;
    }
    return std::distance(mColumnNamesPtr->begin(), it);

}

}
