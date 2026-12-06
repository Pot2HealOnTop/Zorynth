#ifndef __LOCAL_DATA_SOURCES
#define __LOCAL_DATA_SOURCES

#include "data/DataSourceBase.h"
#include "data/DataSourceFilter.h"
#include "data/DataSourceHandle.h"
#include "data/IDataSourceListener.h"
#include <memory>
#include <string>
#include <string_view>

namespace zorynth {
class DataSourceRegistry;
class IDataSourceScope;

class LocalDataSources final : private IDataSourceListener {
public:
  static constexpr int MaxSources = 16;

  LocalDataSources() = default;
  ~LocalDataSources() override;

  void AddValue(std::string_view name, std::unique_ptr<DataSourceBase> source);
  void AddFiltered(std::string_view name, const DataSourceFilter &filter,
                   const std::string_view *paramNames, int paramCount);

  int GetCount() const { return m_count; }
  std::string_view GetName(int index) const;
  DataSourceTypeId GetValueType(int index) const;
  DataSourceTypeId FindType(std::string_view name) const;
  DataSourceBase *FindSource(std::string_view name) const;
  bool IsWritable(std::string_view name) const;

  void Pass(std::string_view name, DataSourceBase &source);
  void Pass(std::string_view name, DataSourceAccess access);
  void PassByName(std::string_view name, std::string_view sourceName);
  void ResolvePassedNames(DataSourceRegistry &registry,
                          const IDataSourceScope *parentScope);

  void CreateFiltered(DataSourceRegistry &registry,
                      const IDataSourceScope *parentScope);
  void DestroyFiltered();

private:
  struct Entry {
    std::string Name;
    DataSourceTypeId ValueType = nullptr;
    const DataSourceFilter *Filter = nullptr;
    std::string ParamNames[DataSourceFilter::MaxParams];
    int ParamCount = 0;
    DataSourceAccess ParamAccesses[DataSourceFilter::MaxParams];
    std::unique_ptr<DataSourceBase> Source;
    DataSourceBase *PassedSource = nullptr;
    DataSourceAccess PassedAccess;
    std::string PassedSourceName;
  };

  const Entry &GetEntry(int index) const;
  Entry &AddEntry(std::string_view name, DataSourceTypeId valueType);
  Entry &FindPassedEntry(std::string_view name, const DataSourceBase &source);
  void ForgetPassed(Entry &entry);
  static DataSourceBase *GetSource(const Entry &entry);
  void OnDataSourceChanged(const DataSourceBase &) override {}
  int FindEntry(std::string_view name, int entryCount) const;
  void CreateEntry(Entry &entry, int entryIndex, DataSourceRegistry &registry,
                   const IDataSourceScope *parentScope);

  Entry m_entries[MaxSources]{};
  int m_count = 0;
};
} // namespace zorynth

#endif // __LOCAL_DATA_SOURCES
