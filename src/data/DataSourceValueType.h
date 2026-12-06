#ifndef __DATA_SOURCE_VALUE_TYPE
#define __DATA_SOURCE_VALUE_TYPE

#include "core/FieldVisitor.h"
#include "data/DataSourceBase.h"
#include "data/ValueDataSource.h"
#include <memory>
#include <string_view>

namespace zorynth {
class DataSourceValueType {
public:
  DataSourceValueType(const DataSourceValueType &) = delete;
  DataSourceValueType &operator=(const DataSourceValueType &) = delete;
  DataSourceValueType(DataSourceValueType &&) = delete;
  DataSourceValueType &operator=(DataSourceValueType &&) = delete;

  std::string_view GetName() const { return m_name; }
  DataSourceTypeId GetValueType() const { return m_valueType; }

  virtual std::unique_ptr<DataSourceBase>
  CreateValue(FieldVisitor &visitor, std::string_view field) const = 0;

  static const DataSourceValueType *Find(std::string_view name);
  static const DataSourceValueType *FindByValueType(DataSourceTypeId valueType);
  static int GetCount();
  static const DataSourceValueType &Get(int index);

protected:
  DataSourceValueType(std::string_view name, DataSourceTypeId valueType);
  ~DataSourceValueType() = default;

private:
  std::string_view m_name;
  DataSourceTypeId m_valueType = nullptr;
};

template <typename T>
class DataSourceValueTypeRegistration final : public DataSourceValueType {
public:
  explicit DataSourceValueTypeRegistration(std::string_view name)
      : DataSourceValueType(name, GetDataSourceTypeId<T>()) {}

  std::unique_ptr<DataSourceBase>
  CreateValue(FieldVisitor &visitor, std::string_view field) const override {
    T value{};
    visitor.Field(field, value);
    return std::make_unique<ValueDataSource<T>>(value);
  }
};
} // namespace zorynth

#endif // __DATA_SOURCE_VALUE_TYPE
