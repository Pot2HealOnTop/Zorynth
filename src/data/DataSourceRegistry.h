#ifndef __DATA_SOURCE_REGISTRY
#define __DATA_SOURCE_REGISTRY

#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/DataSourceHandle.h"
#include "data/DataSourceKey.h"
#include "data/ValueDataSource.h"
#include <cstdint>
#include <memory>
#include <string_view>

namespace zorynth {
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

  template <typename T> bool Contains(DataSourceKey<T> key) const {
    return FindEntry(key.GetValue()) >= 0;
  }

  int CollectUnused();
  int GetCount() const { return m_count; }

private:
  struct Entry {
    std::uint64_t Key = 0;
    std::string_view Name;
    std::unique_ptr<DataSourceBase> Source;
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

  DataSourceBase *FindSource(std::uint64_t key, std::string_view name,
                             DataSourceTypeId valueType) const;
  DataSourceBase &AddSource(std::uint64_t key, std::string_view name,
                            std::unique_ptr<DataSourceBase> source);
  int FindEntry(std::uint64_t key) const;
  [[noreturn]] static void FatalNotValueSource(std::string_view name);

  Entry m_entries[MaxSources]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __DATA_SOURCE_REGISTRY
