#include "ui/UISourceList.h"
#include "core/Fatal.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceValueType.h"
#include "data/LocalDataSources.h"
#include "ui/UIElement.h"

namespace {
constexpr std::string_view UnknownTypeName = "?";
} // namespace

void zorynth::UISourceList::CollectDeclared(const UIElement &element) {
  Clear();
  const LocalDataSources *sources = element.FindLocalSources();
  if (sources != nullptr) {
    AddLocal(*sources);
  }
}

void zorynth::UISourceList::CollectAccessible(const UIElement &element) {
  Clear();
  const UIElement *scope = &element;
  while (scope != nullptr) {
    const LocalDataSources *sources = scope->FindLocalSources();
    if (sources != nullptr) {
      AddLocal(*sources);
    }
    const Handle<const UIElement> parent = scope->GetParent();
    scope = parent.IsValid() ? &parent.Get() : nullptr;
  }
  AddGlobals();
}

const std::string &zorynth::UISourceList::GetName(int index) const {
  return GetSource(index).Name;
}

zorynth::DataSourceTypeId zorynth::UISourceList::GetValueType(int index) const {
  return GetSource(index).ValueType;
}

std::string_view zorynth::UISourceList::GetTypeName(int index) const {
  const DataSourceValueType *type =
      DataSourceValueType::FindByValueType(GetSource(index).ValueType);
  return type == nullptr ? UnknownTypeName : type->GetName();
}

bool zorynth::UISourceList::IsGlobal(int index) const {
  return GetSource(index).IsGlobal;
}

int zorynth::UISourceList::Find(std::string_view name) const {
  for (int index = 0; index < m_count; index++) {
    if (m_sources[index].Name == name) {
      return index;
    }
  }
  return -1;
}

const zorynth::UISourceList::Source &
zorynth::UISourceList::GetSource(int index) const {
  if (index < 0 || index >= m_count) {
    Fatal("UISourceList::GetSource: index out of range");
  }
  return m_sources[index];
}

void zorynth::UISourceList::AddLocal(const LocalDataSources &sources) {
  for (int index = 0; index < sources.GetCount(); index++) {
    Add(sources.GetName(index), sources.GetValueType(index), false);
  }
}

void zorynth::UISourceList::AddGlobals() {
  for (int index = 0; index < DataSourceDeclaration::GetCount(); index++) {
    const DataSourceDeclaration &declaration =
        DataSourceDeclaration::Get(index);
    Add(declaration.GetName(), declaration.GetValueType(), true);
  }
}

void zorynth::UISourceList::Add(std::string_view name,
                                DataSourceTypeId valueType, bool isGlobal) {
  if (Find(name) >= 0) {
    return;
  }
  if (m_count >= MaxSources) {
    Fatal("UISourceList::Add: capacity exceeded");
  }
  m_sources[m_count].Name = name;
  m_sources[m_count].ValueType = valueType;
  m_sources[m_count].IsGlobal = isGlobal;
  m_count++;
}
