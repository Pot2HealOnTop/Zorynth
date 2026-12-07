#ifndef __DATA_SOURCE_REGISTRY
#define __DATA_SOURCE_REGISTRY

#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/DataSourceHandle.h"
#include "data/DataSourceKey.h"
#include "data/FilteredDataSource.h"
#include "data/FilteredDataSourceKey.h"
#include "data/ValueDataSource.h"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

namespace zorynth {
class DynamicDataSourceDeclaration;

class DataSourceRegistry {
public:
  static constexpr int MaxSources = 128;

  DataSourceRegistry() = default;
  DataSourceRegistry(const DataSourceRegistry &) = delete;
  DataSourceRegistry &operator=(const DataSourceRegistry &) = delete;
  DataSourceRegistry(DataSourceRegistry &&) = delete;
  DataSourceRegistry &operator=(DataSourceRegistry &&) = delete;
  ~DataSourceRegistry() = default;

  template <typename T>
  [[nodiscard]] DataSourceHandle<T> Acquire(DataSourceKey<T> key) {
    return DataSourceHandle<T>(
        static_cast<DataSource<T> &>(FindOrCreateValue(key)));
  }

  template <typename T>
  [[nodiscard]] ValueDataSourceHandle<T> AcquireValue(DataSourceKey<T> key) {
    ValueDataSource<T> *value =
        dynamic_cast<ValueDataSource<T> *>(&FindOrCreateValue(key));
    if (value == nullptr) {
      FatalNotValueSource(key.GetName());
    }
    return ValueDataSourceHandle<T>(*value);
  }

  template <typename T>
  [[nodiscard]] ValueDataSourceHandle<T>
  AcquirePersistentValue(DataSourceKey<T> key) {
    ValueDataSourceHandle<T> handle = AcquireValue(key);
    MarkPersistent(key.GetValue());
    return handle;
  }

  template <typename TResult, typename... TParams>
  [[nodiscard]] DataSourceHandle<TResult>
  Acquire(const FilteredDataSourceKey<TResult, TParams...> &key) {
    const DataSourceKey<TResult> resultKey = key.GetKey();
    DataSourceBase *source =
        FindSource(resultKey.GetValue(), resultKey.GetName(),
                   GetDataSourceTypeId<TResult>());
    if (source == nullptr) {
      source = &AddSource(
          resultKey.GetValue(), resultKey.GetName(),
          CreateFiltered(key, std::index_sequence_for<TParams...>{}));
    } else if (dynamic_cast<FilteredDataSource<TResult, TParams...> *>(
                   source) == nullptr) {
      FatalNotFilteredSource(resultKey.GetName());
    }
    return DataSourceHandle<TResult>(
        static_cast<DataSource<TResult> &>(*source));
  }

  template <typename T>
  [[nodiscard]] DataSourceHandle<T> AcquireByName(std::string_view name) {
    return DataSourceHandle<T>(static_cast<DataSource<T> &>(
        FindOrCreateDeclared(name, GetDataSourceTypeId<T>())));
  }

  [[nodiscard]] DataSourceAccess AcquireDeclared(std::string_view name);

  DataSourceBase &FindOrAdd(const DynamicDataSourceDeclaration &declaration);

  template <typename T> bool Contains(DataSourceKey<T> key) const {
    return FindEntry(key.GetValue()) >= 0;
  }

  int CollectUnused();
  int GetCount() const { return m_count; }

private:
  struct Entry {
    std::uint64_t Key = 0;
    std::string Name;
    std::unique_ptr<DataSourceBase> Source;
    bool IsPersistent = false;
  };

  template <typename T>
  DataSourceBase &FindOrCreateValue(DataSourceKey<T> key) {
    DataSourceBase *existing =
        FindSource(key.GetValue(), key.GetName(), GetDataSourceTypeId<T>());
    if (existing != nullptr) {
      return *existing;
    }
    return AddSource(key.GetValue(), key.GetName(),
                     std::make_unique<ValueDataSource<T>>());
  }

  template <typename TResult, typename... TParams, std::size_t... Index>
  std::unique_ptr<DataSourceBase>
  CreateFiltered(const FilteredDataSourceKey<TResult, TParams...> &key,
                 std::index_sequence<Index...>) {
    return std::make_unique<FilteredDataSource<TResult, TParams...>>(
        key.GetFilter(), Acquire(std::get<Index>(key.GetParams()))...);
  }

  DataSourceBase &FindOrCreateDeclared(std::string_view name,
                                       DataSourceTypeId valueType);
  DataSourceBase *FindSource(std::uint64_t key, std::string_view name,
                             DataSourceTypeId valueType) const;
  DataSourceBase &AddSource(std::uint64_t key, std::string_view name,
                            std::unique_ptr<DataSourceBase> source);
  int FindEntry(std::uint64_t key) const;
  void MarkPersistent(std::uint64_t key);
  [[noreturn]] static void FatalNotValueSource(std::string_view name);
  [[noreturn]] static void FatalNotFilteredSource(std::string_view name);

  Entry m_entries[MaxSources]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __DATA_SOURCE_REGISTRY
