#include "data/DataSourceRegistry.h"
#include "core/Fatal.h"
#include <cstddef>
#include <string>

namespace {
void CopyName(std::string_view name, char *destination) {
  for (std::size_t index = 0; index < name.size(); index++) {
    destination[index] = name[index];
  }
  destination[name.size()] = '\0';
}
} // namespace

zorynth::DataSourceRegistry::~DataSourceRegistry() {
  for (int index = 0; index < m_count; index++) {
    m_entries[index].Source->m_registry = nullptr;
  }
}

void zorynth::DataSourceRegistry::Register(std::string_view name,
                                           DataSourceBase &source) {
  if (name.empty()) {
    Fatal("DataSourceRegistry::Register: name is empty");
  }
  if (name.size() > static_cast<std::size_t>(MaxNameLength)) {
    Fatal("DataSourceRegistry::Register: name '" + std::string(name) +
          "' is too long");
  }
  if (source.m_registry != nullptr) {
    Fatal("DataSourceRegistry::Register: source '" + std::string(name) +
          "' is already registered");
  }
  if (FindEntry(name) >= 0) {
    Fatal("DataSourceRegistry::Register: name '" + std::string(name) +
          "' is already used");
  }
  if (m_count >= MaxSources) {
    Fatal("DataSourceRegistry::Register: too many sources");
  }
  Entry &entry = m_entries[m_count];
  CopyName(name, entry.Name);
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
zorynth::DataSourceRegistry::FindSource(std::string_view name,
                                        DataSourceTypeId valueType) const {
  const int entryIndex = FindEntry(name);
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

int zorynth::DataSourceRegistry::FindEntry(std::string_view name) const {
  for (int index = 0; index < m_count; index++) {
    if (std::string_view(m_entries[index].Name) == name) {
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
