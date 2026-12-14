# LazyVariant API

## Namespace

All public classes currently live in:

```cpp
namespace LazyOrm
```

Because this library was extracted from LazyORM, the namespace has not been renamed yet.

## Header overview

```cpp
#include <DbVariant.h>
#include <DbList.h>
#include <Result.h>
#include <ResultRow.h>
```

## DbVariant

`DbVariant` is the core value container.

```cpp
class DbVariant : public std::variant<
    std::monostate,
    std::string,
    UnsignedIntegerVariant,
    SignedIntegerVariant,
    SignedFloatingPointVariant,
    bool,
    BlobType,
    DbListType
>
```

### Type aliases

```cpp
using UnsignedIntegerVariant = std::variant<
    unsigned short,
    unsigned int,
    unsigned long,
    unsigned long long
>;

using SignedIntegerVariant = std::variant<
    short,
    int,
    long,
    long long
>;

using SignedFloatingPointVariant = std::variant<
    float,
    double,
    long double
>;
```

### Construction

```cpp
LazyOrm::DbVariant empty;
LazyOrm::DbVariant text = "hello";
LazyOrm::DbVariant number = 42;
LazyOrm::DbVariant decimal = 3.14;
LazyOrm::DbVariant flag = true;
```

### Assignment helper

```cpp
DbVariant& set(DbVariant newVariant);
```

Example:

```cpp
LazyOrm::DbVariant value = 1;
value.set("changed");
```

### Type inspection

```cpp
std::string typeName() const;
bool isMonostate();
bool isNumeric() const;
```

`typeName()` returns one of:

```text
string
uint
int
float
boolean
blob
list
```

For `std::monostate`, it returns an empty string.
`toString()` also returns empty for monostate. `setQuote()` renders monostate
and the legacy string sentinel `"NULL"` as SQL NULL. Blobs use their bytes
without sentinel interpretation. `toBlob()` and `toList()` return owned copies.

### Conversion methods

```cpp
std::string toString() const;
unsigned long long toULongLong() const;
long long toLongLong() const;
long double toLongDouble() const;
bool toBool() const;
```

Example:

```cpp
LazyOrm::DbVariant value = "42";

value.toString();      // "42"
value.toLongLong();    // 42
value.toULongLong();   // 42
value.toLongDouble();  // 42.0
value.toBool();        // true
```

Numeric conversion failures return zero. Allocation errors propagate. Integer
getters reject nonfinite or out-of-range values. Floating inputs truncate
toward zero within range. Numeric strings must pass a spelling and precision
check. Integer formatting preserves all digits. Boolean conversion tests
positivity for numbers and nonemptiness for strings, lists and blobs.

### String helpers

```cpp
std::string toLowerString() const;
std::string toUpperString() const;
bool empty();
const size_t length() const;
bool contains(std::string substr) const;
bool startsWith(std::string prefix, bool caseSensitive = true) const;
std::string trim() const;
```

`startsWith(prefix, false)` folds both strings to lower case.

### SQL-fragment helpers

```cpp
std::string setQuote() const;
std::string setBackTick() const;
std::string setDoubleQuote() const;
std::string toCleanString() const;
bool isUpdate() const;
```

Example:

```cpp
LazyOrm::DbVariant value = "O'Reilly";
value.setQuote(); // 'O\'Reilly'
```

Use these helpers for controlled SQL-generation internals only. For external input, prefer prepared statements and bound parameters.

### Type mutation helpers

```cpp
DbVariant alterStringToBestMatchType();
DbVariant alterStringToNumber();
```

Example:

```cpp
LazyOrm::DbVariant value = "123";
auto converted = value.alterStringToBestMatchType();
```

### Comparisons

```cpp
bool operator==(std::monostate);
bool operator==(std::string);
bool operator==(const char *);
bool operator==(unsigned long long);
bool operator==(long long);
bool operator==(long double);
bool operator==(bool);
```

Example:

```cpp
LazyOrm::DbVariant value = 42;

if (value == 42LL) {
    // matched
}
```

### Alias helper

```cpp
static const std::string as(const std::string& columnName, const std::string& asName);
```

Example:

```cpp
LazyOrm::DbVariant::as("users.name", "user_name");
```

## DbList

`DbList` stores a typed list, initially empty. Keep the `toList()` copy alive
while using its iterators or references returned by `at()`.

```cpp
class DbList : public DbVariant
```

### Constructors

```cpp
DbList();
DbList(std::initializer_list<DbVariant> input);
```

### Methods

```cpp
void setList(std::vector<DbVariant> list);
```

Example:

```cpp
LazyOrm::DbList ids = {1, 2, 3};
ids.toString(); // [no'](1,2,3)
```

## ResultRow

`ResultRow` represents a single result row.

```cpp
class ResultRow : public std::unordered_map<uint, DbVariant>
```

### Serialization

```cpp
std::string toString() const;
std::string toIndentedString() const;
```

Example:

```cpp
LazyOrm::ResultRow row;
row.insert("name", "Kimia");
row.insert("age", 22);

row.toString();
```

### Value access

```cpp
DbVariant value(const std::string key, const DbVariant dbVariant = {}) const;
DbVariant operator[](const std::string key) const;
DbVariant at(unsigned long long columnIndex) const;
DbVariant value(unsigned long long columnIndex) const;
```

Example:

```cpp
row.value("name").toString();
row["age"].toLongLong();
row.at(0);
```

Numeric access uses stored column keys, independently of unordered-map iteration
order. A missing numeric cell returns a monostate. Named `value()` returns its
fallback if the column name or its cell is missing. Serialization still visits
cells in unordered-map iteration order.

### Insert/update

```cpp
void insert(const std::string key, const DbVariant dbVariant);
```

This uses `insert_or_assign`, so inserting an existing key updates the value.
New column names are published only after cell insertion succeeds. Null schema
pointers passed to `setColumnNamesPtr()` throw `std::invalid_argument` without
modifying the row. Moves retain usable shared schema ownership in the source.
Copy assignment replaces the complete row after copying succeeds. Swapping
rows also swaps schemas. Named insertion throws `std::invalid_argument` if the
next index already contains an unnamed cell. Serialization requires names for
every stored key and throws `std::out_of_range` for missing names. Monostate
renders as `null`.

## Result

`Result` represents a result set.

```cpp
class Result : public std::vector<ResultRow>
```

All constructors initialize query state to `UndefinedQuery`, affected rows and
insert ID to zero, and error text to empty. Status and error text remain separate
caller-managed fields; neither setter clears rows or changes the other field.
`clear()` clears rows only. Assign `Result{}` to reset all state. Copy assignment
commits complete copied state or leaves the destination unchanged. Moves reset
the source result to its default state, and self-assignment preserves state.

`setColumnNames()` reattaches the schema to existing rows. Its shared-pointer
overload rejects null with `std::invalid_argument` before modifying state. The
pointer overload intentionally shares mutable names; the vector overload copies
them. Rows own their schema through shared pointers and can outlive their result.
A result without a schema retains self-describing rows' names on insertion.
Explicit empty schemas are shared too. Growth by `resize()` attaches the schema
to new rows. Swapping results exchanges rows and metadata. Replacing a row via
a reference replaces its schema until `setColumnNames()` is called again.
Reading a result never reattaches names. Row references follow vector rules.

### Serialization

```cpp
std::string toString() const;
std::string toIndentedString() const;
```

### Error handling

```cpp
bool hasError() const;
void setError(std::string errorMessage);
std::string errorMessage() const;
```

Example:

```cpp
LazyOrm::Result result;
result.setError("connection failed");

if (result.hasError()) {
    auto error = result.errorMessage();
}
```

### Metadata

```cpp
size_t affectedRows() const;
void setAffectedRows(size_t affectedRows);

unsigned long long insertId() const;
void setInsertId(unsigned long long insertId);

void setColumnNames(const std::vector<std::string>& columnNames);
std::vector<std::string> columnNames();
std::string columnName(size_t index);
size_t columnsSize() const;
```

### Row access

```cpp
ResultRow value(unsigned long long index);
```

Example:

```cpp
LazyOrm::ResultRow first = result.value(0);
```

If the index is out of range, an empty `ResultRow` is returned.
