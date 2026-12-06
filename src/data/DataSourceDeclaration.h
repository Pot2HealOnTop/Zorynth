#ifndef __DATA_SOURCE_DECLARATION
#define __DATA_SOURCE_DECLARATION

#include "data/DataSourceBase.h"
#include "data/DataSourceKey.h"
#include "data/DataSourceRegistry.h"
#include "data/FilteredDataSourceKey.h"
#include <string>
#include <string_view>

namespace zorynth {
class DataSourceDeclaration {
public:
  DataSourceDeclaration(const DataSourceDeclaration &) = delete;
  DataSourceDeclaration &operator=(const DataSourceDeclaration &) = delete;
  DataSourceDeclaration(DataSourceDeclaration &&) = delete;
  DataSourceDeclaration &operator=(DataSourceDeclaration &&) = delete;

  std::string_view GetName() const { return m_name; }
  DataSourceTypeId GetValueType() const { return m_valueType; }

  virtual DataSourceBase &FindOrCreate(DataSourceRegistry &registry) const = 0;
  virtual bool IsWritable() const = 0;

  static const DataSourceDeclaration *Find(std::string_view name);
  static bool IsValidName(std::string_view name);
  static int GetCount();
  static const DataSourceDeclaration &Get(int index);

protected:
  DataSourceDeclaration(std::string_view name, DataSourceTypeId valueType);
  ~DataSourceDeclaration();

private:
  std::string m_name;
  DataSourceTypeId m_valueType = nullptr;
};

template <typename T>
class DataSourceRegistration final : public DataSourceDeclaration {
public:
  explicit DataSourceRegistration(DataSourceKey<T> key)
      : DataSourceDeclaration(key.GetName(), GetDataSourceTypeId<T>()),
        m_key(key) {}

  DataSourceBase &FindOrCreate(DataSourceRegistry &registry) const override;
  bool IsWritable() const override { return true; }

private:
  DataSourceKey<T> m_key;
};

template <typename TResult, typename... TParams>
class FilteredDataSourceRegistration final : public DataSourceDeclaration {
public:
  explicit FilteredDataSourceRegistration(
      const FilteredDataSourceKey<TResult, TParams...> &key)
      : DataSourceDeclaration(key.GetKey().GetName(),
                              GetDataSourceTypeId<TResult>()),
        m_key(key) {}

  DataSourceBase &FindOrCreate(DataSourceRegistry &registry) const override;
  bool IsWritable() const override { return false; }

private:
  FilteredDataSourceKey<TResult, TParams...> m_key;
};

template <typename T>
DataSourceBase &
DataSourceRegistration<T>::FindOrCreate(DataSourceRegistry &registry) const {
  return registry.Acquire(m_key).Get();
}

template <typename TResult, typename... TParams>
DataSourceBase &
FilteredDataSourceRegistration<TResult, TParams...>::FindOrCreate(
    DataSourceRegistry &registry) const {
  return registry.Acquire(m_key).Get();
}
} // namespace zorynth

#define REGISTER_DATA_SOURCE(key)                                              \
  const zorynth::DataSourceRegistration key##Registration(zorynth::key)

#define REGISTER_FILTERED_DATA_SOURCE(key)                                     \
  const zorynth::FilteredDataSourceRegistration key##Registration(zorynth::key)

#endif // __DATA_SOURCE_DECLARATION
