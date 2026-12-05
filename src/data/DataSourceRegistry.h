#ifndef __DATA_SOURCE_REGISTRY
#define __DATA_SOURCE_REGISTRY

#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/DataSourceKey.h"
#include <cstdint>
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
  ~DataSourceRegistry();

  template <typename T>
  void Register(DataSourceKey<T> key, DataSource<T> &source) {
    RegisterSource(key.GetValue(), key.GetName(), source);
  }
  void Unregister(DataSourceBase &source);

  template <typename T> DataSource<T> *Find(DataSourceKey<T> key) const {
    return static_cast<DataSource<T> *>(
        FindSource(key.GetValue(), key.GetName(), GetDataSourceTypeId<T>()));
  }

  int GetCount() const { return m_count; }

private:
  struct Entry {
    std::uint64_t Key = 0;
    std::string_view Name;
    DataSourceBase *Source = nullptr;
  };

  void RegisterSource(std::uint64_t key, std::string_view name,
                      DataSourceBase &source);
  DataSourceBase *FindSource(std::uint64_t key, std::string_view name,
                             DataSourceTypeId valueType) const;
  int FindEntry(std::uint64_t key) const;
  int FindEntry(const DataSourceBase &source) const;

  Entry m_entries[MaxSources]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __DATA_SOURCE_REGISTRY
