#include "data/DataSourceRegistry.h"
#include "core/Fatal.h"
#include <string>

zorynth::DataSourceRegistry::~DataSourceRegistry() {
  for (int index = 0; index < m_count; index++) {
    m_entries[index].Source->m_registry = nullptr;
  }
}

void zorynth::DataSourceRegistry::RegisterSource(std::uint64_t key,
                                                 std::string_view name,
                                                 DataSourceBase &source) {
  if (source.m_registry != nullptr) {
    Fatal("DataSourceRegistry::Register: source '" + std::string(name) +
          "' is already registered");
  }
  const int existing = FindEntry(key);
  if (existing >= 0) {
    Fatal("DataSourceRegistry::Register: key '" + std::string(name) +
          "' collides with '" + std::string(m_entries[existing].Name) + "'");
  }
  if (m_count >= MaxSources) {
    Fatal("DataSourceRegistry::Register: too many sources");
  }
  Entry &entry = m_entries[m_count];
  entry.Key = key;
  entry.Name = name;
  entry.Source = &source;
  m_count++;
  source.m_registry = this;
}

void zorynth::DataSourceRegistry::Unregister(DataSourceBase &source) {
  const int entryIndex = FindEntry(source);
  if (entryIndex < 0) {
    Fatal("DataSourceRegistry::Unregister: source is not registered here");
  }
  m_count--;
  m_entries[entryIndex] = m_entries[m_count];
  m_entries[m_count] = Entry{};
  source.m_registry = nullptr;
}

zorynth::DataSourceBase *
zorynth::DataSourceRegistry::FindSource(std::uint64_t key,
                                        std::string_view name,
                                        DataSourceTypeId valueType) const {
  const int entryIndex = FindEntry(key);
  if (entryIndex < 0) {
    return nullptr;
  }
  DataSourceBase *source = m_entries[entryIndex].Source;
  if (source->GetValueType() != valueType) {
    Fatal("DataSourceRegistry::Find: source '" + std::string(name) +
          "' holds another value type");
  }
  return source;
}

int zorynth::DataSourceRegistry::FindEntry(std::uint64_t key) const {
  for (int index = 0; index < m_count; index++) {
    if (m_entries[index].Key == key) {
      return index;
    }
  }
  return -1;
}

int zorynth::DataSourceRegistry::FindEntry(const DataSourceBase &source) const {
  for (int index = 0; index < m_count; index++) {
    if (m_entries[index].Source == &source) {
      return index;
    }
  }
  return -1;
}
