#include "data/DataSourceDeclaration.h"
#include "core/Fatal.h"
#include <string>

namespace {
constexpr int MaxDeclarations = 128;

struct DeclarationTable {
  const zorynth::DataSourceDeclaration *Declarations[MaxDeclarations]{};
  int Count = 0;
};

DeclarationTable &GetTable() {
  static DeclarationTable table;
  return table;
}
} // namespace

zorynth::DataSourceDeclaration::DataSourceDeclaration(
    std::string_view name, DataSourceTypeId valueType)
    : m_name(name), m_valueType(valueType) {
  if (Find(name) != nullptr) {
    Fatal("DataSourceDeclaration: source '" + std::string(name) +
          "' is declared twice");
  }
  DeclarationTable &table = GetTable();
  if (table.Count >= MaxDeclarations) {
    Fatal("DataSourceDeclaration: too many declarations, cannot add '" +
          std::string(name) + "'");
  }
  table.Declarations[table.Count] = this;
  table.Count++;
}

zorynth::DataSourceDeclaration::~DataSourceDeclaration() {
  DeclarationTable &table = GetTable();
  for (int index = 0; index < table.Count; index++) {
    if (table.Declarations[index] != this) {
      continue;
    }
    for (int next = index + 1; next < table.Count; next++) {
      table.Declarations[next - 1] = table.Declarations[next];
    }
    table.Count--;
    table.Declarations[table.Count] = nullptr;
    return;
  }
}

const zorynth::DataSourceDeclaration *
zorynth::DataSourceDeclaration::Find(std::string_view name) {
  const DeclarationTable &table = GetTable();
  for (int index = 0; index < table.Count; index++) {
    if (table.Declarations[index]->GetName() == name) {
      return table.Declarations[index];
    }
  }
  return nullptr;
}

bool zorynth::DataSourceDeclaration::IsValidName(std::string_view name) {
  if (name.empty()) {
    return false;
  }
  for (const char character : name) {
    const bool isLower = character >= 'a' && character <= 'z';
    const bool isDigit = character >= '0' && character <= '9';
    if (!isLower && !isDigit && character != '_' && character != '.') {
      return false;
    }
  }
  return true;
}

int zorynth::DataSourceDeclaration::GetCount() { return GetTable().Count; }

const zorynth::DataSourceDeclaration &
zorynth::DataSourceDeclaration::Get(int index) {
  if (index < 0 || index >= GetCount()) {
    Fatal("DataSourceDeclaration::Get: index out of range");
  }
  return *GetTable().Declarations[index];
}
