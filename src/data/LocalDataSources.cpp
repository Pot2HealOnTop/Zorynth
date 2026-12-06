#include "data/LocalDataSources.h"
#include "core/Fatal.h"
#include "data/DataSourceRegistry.h"
#include "data/IDataSourceScope.h"
#include <utility>

void zorynth::LocalDataSources::AddValue(
    std::string_view name, std::unique_ptr<DataSourceBase> source) {
  if (source == nullptr) {
    Fatal("LocalDataSources::AddValue: source '" + std::string(name) +
          "' is null");
  }
  Entry &entry = AddEntry(name, source->GetValueType());
  entry.Source = std::move(source);
}

void zorynth::LocalDataSources::AddFiltered(std::string_view name,
                                            const DataSourceFilter &filter,
                                            const std::string_view *paramNames,
                                            int paramCount) {
  if (paramCount != filter.GetParamCount()) {
    Fatal("LocalDataSources::AddFiltered: source '" + std::string(name) +
          "' gives a wrong param count to filter '" +
          std::string(filter.GetName()) + "'");
  }
  Entry &entry = AddEntry(name, filter.GetResultType());
  entry.Filter = &filter;
  entry.ParamCount = paramCount;
  for (int index = 0; index < paramCount; index++) {
    entry.ParamNames[index] = paramNames[index];
  }
}

std::string_view zorynth::LocalDataSources::GetName(int index) const {
  return GetEntry(index).Name;
}

zorynth::DataSourceTypeId
zorynth::LocalDataSources::GetValueType(int index) const {
  return GetEntry(index).ValueType;
}

const zorynth::LocalDataSources::Entry &
zorynth::LocalDataSources::GetEntry(int index) const {
  if (index < 0 || index >= m_count) {
    Fatal("LocalDataSources::GetEntry: index out of range");
  }
  return m_entries[index];
}

zorynth::DataSourceTypeId
zorynth::LocalDataSources::FindType(std::string_view name) const {
  const int index = FindEntry(name, m_count);
  return index < 0 ? nullptr : m_entries[index].ValueType;
}

zorynth::DataSourceBase *
zorynth::LocalDataSources::FindSource(std::string_view name) const {
  const int index = FindEntry(name, m_count);
  return index < 0 ? nullptr : GetSource(m_entries[index]);
}

bool zorynth::LocalDataSources::IsWritable(std::string_view name) const {
  const int index = FindEntry(name, m_count);
  return index >= 0 && m_entries[index].Filter == nullptr;
}

zorynth::LocalDataSources::~LocalDataSources() {
  for (int index = 0; index < m_count; index++) {
    ForgetPassed(m_entries[index]);
  }
}

void zorynth::LocalDataSources::Pass(std::string_view name,
                                     DataSourceBase &source) {
  Entry &entry = FindPassedEntry(name, source);
  entry.PassedSource = &source;
  if (!source.IsSubscribed(*this)) {
    source.Subscribe(*this);
  }
}

void zorynth::LocalDataSources::Pass(std::string_view name,
                                     DataSourceAccess access) {
  Entry &entry = FindPassedEntry(name, access.GetSource());
  entry.PassedSource = &access.GetSource();
  entry.PassedAccess = std::move(access);
}

void zorynth::LocalDataSources::PassByName(std::string_view name,
                                           std::string_view sourceName) {
  const int index = FindEntry(name, m_count);
  if (index < 0) {
    Fatal("LocalDataSources::PassByName: no local source '" +
          std::string(name) + "' to pass a source to");
  }
  m_entries[index].PassedSourceName = sourceName;
}

void zorynth::LocalDataSources::ResolvePassedNames(
    DataSourceRegistry &registry, const IDataSourceScope *parentScope) {
  for (int index = 0; index < m_count; index++) {
    Entry &entry = m_entries[index];
    if (entry.PassedSourceName.empty()) {
      continue;
    }
    const std::string sourceName = std::move(entry.PassedSourceName);
    entry.PassedSourceName.clear();
    DataSourceBase *local = parentScope != nullptr
                                ? parentScope->FindLocalSource(sourceName)
                                : nullptr;
    if (local != nullptr) {
      Pass(entry.Name, *local);
    } else {
      Pass(entry.Name, registry.AcquireDeclared(sourceName));
    }
  }
}

void zorynth::LocalDataSources::CreateFiltered(
    DataSourceRegistry &registry, const IDataSourceScope *parentScope) {
  for (int index = 0; index < m_count; index++) {
    Entry &entry = m_entries[index];
    if (entry.Filter != nullptr && entry.Source == nullptr &&
        entry.PassedSource == nullptr) {
      CreateEntry(entry, index, registry, parentScope);
    }
  }
}

void zorynth::LocalDataSources::DestroyFiltered() {
  for (int index = m_count - 1; index >= 0; index--) {
    Entry &entry = m_entries[index];
    if (entry.Filter == nullptr) {
      continue;
    }
    entry.Source.reset();
    for (int param = 0; param < entry.ParamCount; param++) {
      entry.ParamAccesses[param].Reset();
    }
  }
}

zorynth::LocalDataSources::Entry &
zorynth::LocalDataSources::AddEntry(std::string_view name,
                                    DataSourceTypeId valueType) {
  if (FindEntry(name, m_count) >= 0) {
    Fatal("LocalDataSources: source '" + std::string(name) +
          "' is declared twice");
  }
  if (m_count >= MaxSources) {
    Fatal("LocalDataSources: too many sources, cannot add '" +
          std::string(name) + "'");
  }
  Entry &entry = m_entries[m_count];
  entry.Name = name;
  entry.ValueType = valueType;
  m_count++;
  return entry;
}

zorynth::LocalDataSources::Entry &
zorynth::LocalDataSources::FindPassedEntry(std::string_view name,
                                           const DataSourceBase &source) {
  const int index = FindEntry(name, m_count);
  if (index < 0) {
    Fatal("LocalDataSources::Pass: no local source '" + std::string(name) +
          "' to pass a source to");
  }
  Entry &entry = m_entries[index];
  if (source.GetValueType() != entry.ValueType) {
    Fatal("LocalDataSources::Pass: source passed to '" + std::string(name) +
          "' holds another value type");
  }
  ForgetPassed(entry);
  return entry;
}

void zorynth::LocalDataSources::ForgetPassed(Entry &entry) {
  DataSourceBase *passed = entry.PassedSource;
  entry.PassedSource = nullptr;
  if (passed == nullptr || entry.PassedAccess.IsValid()) {
    entry.PassedAccess.Reset();
    return;
  }
  for (int index = 0; index < m_count; index++) {
    if (m_entries[index].PassedSource == passed &&
        !m_entries[index].PassedAccess.IsValid()) {
      return;
    }
  }
  passed->Unsubscribe(*this);
}

zorynth::DataSourceBase *
zorynth::LocalDataSources::GetSource(const Entry &entry) {
  return entry.PassedSource != nullptr ? entry.PassedSource
                                       : entry.Source.get();
}

int zorynth::LocalDataSources::FindEntry(std::string_view name,
                                         int entryCount) const {
  for (int index = 0; index < entryCount; index++) {
    if (m_entries[index].Name == name) {
      return index;
    }
  }
  return -1;
}

void zorynth::LocalDataSources::CreateEntry(
    Entry &entry, int entryIndex, DataSourceRegistry &registry,
    const IDataSourceScope *parentScope) {
  DataSourceBase *params[DataSourceFilter::MaxParams]{};
  for (int param = 0; param < entry.ParamCount; param++) {
    const std::string &paramName = entry.ParamNames[param];
    const int earlier = FindEntry(paramName, entryIndex);
    if (earlier >= 0) {
      params[param] = GetSource(m_entries[earlier]);
    } else if (parentScope != nullptr &&
               parentScope->FindLocalType(paramName) != nullptr) {
      params[param] = parentScope->FindLocalSource(paramName);
    } else {
      entry.ParamAccesses[param] = registry.AcquireDeclared(paramName);
      params[param] = &entry.ParamAccesses[param].GetSource();
    }
    if (params[param] == nullptr) {
      Fatal("LocalDataSources: param '" + paramName + "' of source '" +
            entry.Name + "' is not created yet");
    }
  }
  entry.Source = entry.Filter->CreateSource(params, entry.ParamCount);
}
