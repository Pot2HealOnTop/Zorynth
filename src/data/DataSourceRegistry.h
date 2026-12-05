#ifndef __DATA_SOURCE_REGISTRY
#define __DATA_SOURCE_REGISTRY

#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include <string_view>

namespace zorynth {
class DataSourceRegistry {
public:
  static constexpr int MaxSources = 128;
  static constexpr int MaxNameLength = 63;

  DataSourceRegistry() = default;
  DataSourceRegistry(const DataSourceRegistry &) = delete;
  DataSourceRegistry &operator=(const DataSourceRegistry &) = delete;
  DataSourceRegistry(DataSourceRegistry &&) = delete;
  DataSourceRegistry &operator=(DataSourceRegistry &&) = delete;
  ~DataSourceRegistry();

  void Register(std::string_view name, DataSourceBase &source);
  void Unregister(DataSourceBase &source);

  template <typename T> DataSource<T> *Find(std::string_view name) const {
    return static_cast<DataSource<T> *>(
        FindSource(name, GetDataSourceTypeId<T>()));
  }

  int GetCount() const { return m_count; }

private:
  struct Entry {
    char Name[MaxNameLength + 1]{};
    DataSourceBase *Source = nullptr;
  };

  DataSourceBase *FindSource(std::string_view name,
                             DataSourceTypeId valueType) const;
  int FindEntry(std::string_view name) const;
  int FindEntry(const DataSourceBase &source) const;

  Entry m_entries[MaxSources]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __DATA_SOURCE_REGISTRY
