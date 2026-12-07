#include "data/DataSourceRegistry.h"
#include "core/Fatal.h"
#include "core/Hash.h"
#include "data/DataSourceDeclaration.h"
#include "data/DynamicDataSourceDeclaration.h"
#include <string>
#include <utility>

int zorynth::DataSourceRegistry::CollectUnused() {
  int collected = 0;
  for (int index = m_count - 1; index >= 0; index--) {
    if (m_entries[index].IsPersistent || m_entries[index].Source->IsUsed()) {
      continue;
    }
    m_count--;
    m_entries[index] = std::move(m_entries[m_count]);
    m_entries[m_count] = Entry{};
    collected++;
  }
  return collected;
}

zorynth::DataSourceAccess
zorynth::DataSourceRegistry::AcquireDeclared(std::string_view name) {
  const DataSourceDeclaration *declaration = DataSourceDeclaration::Find(name);
  if (declaration == nullptr) {
    Fatal("DataSourceRegistry::AcquireDeclared: unknown source '" +
          std::string(name) + "'");
  }
  return DataSourceAccess(declaration->FindOrCreate(*this));
}

zorynth::DataSourceBase &zorynth::DataSourceRegistry::FindOrAdd(
    const DynamicDataSourceDeclaration &declaration) {
  const std::string_view name = declaration.GetName();
  const std::uint64_t key = HashFnv1a(name);
  DataSourceBase *existing = FindSource(key, name, declaration.GetValueType());
  if (existing != nullptr) {
    return *existing;
  }
  DataSourceBase &source =
      AddSource(key, name, declaration.CreateSource(*this));
  m_entries[m_count - 1].IsPersistent = declaration.IsPersistent();
  return source;
}

zorynth::DataSourceBase &
zorynth::DataSourceRegistry::FindOrCreateDeclared(std::string_view name,
                                                  DataSourceTypeId valueType) {
  const DataSourceDeclaration *declaration = DataSourceDeclaration::Find(name);
  if (declaration == nullptr) {
    Fatal("DataSourceRegistry::AcquireByName: unknown source '" +
          std::string(name) + "'");
  }
  if (declaration->GetValueType() != valueType) {
    Fatal("DataSourceRegistry::AcquireByName: source '" + std::string(name) +
          "' holds another value type");
  }
  return declaration->FindOrCreate(*this);
}

zorynth::DataSourceBase *
zorynth::DataSourceRegistry::FindSource(std::uint64_t key,
                                        std::string_view name,
                                        DataSourceTypeId valueType) const {
  const int entryIndex = FindEntry(key);
  if (entryIndex < 0) {
    return nullptr;
  }
  const Entry &entry = m_entries[entryIndex];
  if (entry.Name != name) {
    Fatal("DataSourceRegistry: key '" + std::string(name) +
          "' collides with '" + std::string(entry.Name) + "'");
  }
  if (entry.Source->GetValueType() != valueType) {
    Fatal("DataSourceRegistry: source '" + std::string(name) +
          "' holds another value type");
  }
  return entry.Source.get();
}

zorynth::DataSourceBase &
zorynth::DataSourceRegistry::AddSource(std::uint64_t key, std::string_view name,
                                       std::unique_ptr<DataSourceBase> source) {
  if (m_count >= MaxSources) {
    Fatal("DataSourceRegistry: too many sources, cannot add '" +
          std::string(name) + "'");
  }
  Entry &entry = m_entries[m_count];
  entry.Key = key;
  entry.Name = name;
  entry.Source = std::move(source);
  m_count++;
  return *entry.Source;
}

int zorynth::DataSourceRegistry::FindEntry(std::uint64_t key) const {
  for (int index = 0; index < m_count; index++) {
    if (m_entries[index].Key == key) {
      return index;
    }
  }
  return -1;
}

void zorynth::DataSourceRegistry::FatalNotValueSource(std::string_view name) {
  Fatal("DataSourceRegistry::AcquireValue: source '" + std::string(name) +
        "' is not a value source");
}

void zorynth::DataSourceRegistry::FatalNotFilteredSource(
    std::string_view name) {
  Fatal("DataSourceRegistry::Acquire: source '" + std::string(name) +
        "' exists but is not this filtered source");
}

void zorynth::DataSourceRegistry::MarkPersistent(std::uint64_t key) {
  const int entryIndex = FindEntry(key);
  if (entryIndex < 0) {
    Fatal("DataSourceRegistry::MarkPersistent: unknown source");
  }
  m_entries[entryIndex].IsPersistent = true;
}
