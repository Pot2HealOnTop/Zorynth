#include "core/FieldNameCollector.h"
#include "core/Fatal.h"

const std::string &zorynth::FieldNameCollector::GetName(int index) const {
  if (index < 0 || index >= m_count) {
    Fatal("FieldNameCollector::GetName: index out of range");
  }
  return m_names[index];
}

bool zorynth::FieldNameCollector::IsBindable(int index) const {
  GetName(index);
  return m_isBindable[index];
}

zorynth::FieldVisitor::BindingFieldKind
zorynth::FieldNameCollector::BindingField(std::string_view name, std::string &,
                                          std::string &, std::string &,
                                          DataSourceTypeId) {
  Add(name, true);
  return BindingFieldKind::Absent;
}

zorynth::FieldVisitor *
zorynth::FieldNameCollector::BeginObject(std::string_view name, int &,
                                         const std::string_view *, int) {
  Add(name);
  return nullptr;
}

bool zorynth::FieldNameCollector::ComponentField(std::string_view name,
                                                 bool (*)(const Component &),
                                                 Handle<Component> &) {
  Add(name);
  return false;
}

void zorynth::FieldNameCollector::Add(std::string_view name, bool isBindable) {
  for (int index = 0; index < m_count; index++) {
    if (m_names[index] == name) {
      m_isBindable[index] = m_isBindable[index] || isBindable;
      return;
    }
  }
  if (m_count >= MaxFields) {
    Fatal("FieldNameCollector::Add: field capacity exceeded");
  }
  m_names[m_count] = name;
  m_isBindable[m_count] = isBindable;
  m_count++;
}
