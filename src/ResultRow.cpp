#include "ResultRow.h"
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

namespace LazyOrm {

void ResultRow::swap(ResultRow &other) noexcept
{
    Base::swap(other);
    mColumnNamesPtr.swap(other.mColumnNamesPtr);
}

ResultRow &ResultRow::operator=(const ResultRow &other)
{
    if (this != &other) {
        ResultRow replacement(other);
        swap(replacement);
    }
    return *this;
}

ResultRow::ResultRow(ResultRow &&other) noexcept
    : Base(std::move(other)), mColumnNamesPtr(other.mColumnNamesPtr)
{
}

ResultRow &ResultRow::operator=(ResultRow &&other) noexcept
{
    if (this != &other) {
        Base::operator=(std::move(other));
        mColumnNamesPtr = other.mColumnNamesPtr;
    }
    return *this;
}

std::string ResultRow::toString() const
{
    std::string retStr="{";
    bool first = true;
    for(const auto &[key, value] : *this){

        if (!first) {
            retStr.append(",");
        }
        first = false;

        const auto &keyStr = mColumnNamesPtr->at(key);
        retStr.append("\""+keyStr+"\"");
        retStr.append(":");
        if(value.typeName().empty()){
            retStr.append("null");
        } else if(value.typeName()=="string"){
            retStr.append("\""+value.toString()+"\"");
        } else {
            retStr.append(value.toString());
        }
    }
    retStr.append("}");
    return retStr;
}

std::string ResultRow::toIndentedString() const
{
    std::string retStr="\n  {";
    bool first = true;
    for(const auto &[key, value] : *this){

        if (!first) {
            retStr.append(",");
        }
        first = false;

        const auto &keyStr = mColumnNamesPtr->at(key);
        retStr.append("\n   \""+keyStr+"\"");
        retStr.append(":");
        if(value.typeName().empty()){
            retStr.append("null");
        } else if(value.typeName()=="string"){
            retStr.append("\""+value.toString()+"\"");
        } else {
            retStr.append(value.toString());
        }
    }
    retStr.append("\n  }");
    return retStr;
}

LazyOrm::DbVariant ResultRow::value(const std::string key, const DbVariant dbVariant) const
{
    const auto &index = findColumnIndex(key);
    if(index == mColumnNamesPtr->size() || index > std::numeric_limits<uint>::max()){
        return dbVariant;
    }
    const auto entry = Base::find(static_cast<uint>(index));
    return entry == Base::end() ? dbVariant : entry->second;
}

void ResultRow::insert(const std::string key, DbVariant dbVariant)
{
    const auto &index = findColumnIndex(key);
    if(index > std::numeric_limits<uint>::max()){
        throw std::length_error("ResultRow column index exceeds storage range");
    }
    if(index < mColumnNamesPtr->size()){
        insert_or_assign(static_cast<uint>(index), std::move(dbVariant));
        return;
    }
    const auto newIndex = mColumnNamesPtr->size();
    if (Base::contains(static_cast<uint>(newIndex))) {
        throw std::invalid_argument("New column would overwrite an unnamed cell");
    }
    // Allocate the extended schema before inserting a cell. Publishing the new
    // name only after insertion succeeds avoids partially modified shared names.
    auto names = *mColumnNamesPtr;
    names.push_back(key);
    insert_or_assign(static_cast<uint>(newIndex), std::move(dbVariant));
    mColumnNamesPtr->swap(names);
}

LazyOrm::DbVariant ResultRow::operator[](const std::string key) const
{
    return this->value(key);
}

LazyOrm::DbVariant ResultRow::at(unsigned long long columnIndex) const
{
    if (columnIndex > std::numeric_limits<uint>::max()) {
        return {};
    }
    const auto entry = Base::find(static_cast<uint>(columnIndex));
    return entry == Base::end() ? DbVariant{} : entry->second;
}

LazyOrm::DbVariant ResultRow::value(unsigned long long columnIndex) const
{
    return ResultRow::at(columnIndex);
}

void ResultRow::setColumnNamesPtr(std::shared_ptr<std::vector<std::string> > newColumnNamesPtr)
{
    if (!newColumnNamesPtr) {
        throw std::invalid_argument("ResultRow column names must not be null");
    }
    mColumnNamesPtr = newColumnNamesPtr;
}

size_t ResultRow::findColumnIndex(const std::string &name) const
{
    const auto it= std::find(mColumnNamesPtr->begin(), mColumnNamesPtr->end(), name);
    return std::distance(mColumnNamesPtr->begin(), it);

}


}
