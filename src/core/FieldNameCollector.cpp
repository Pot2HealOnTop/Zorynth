#include "core/FieldNameCollector.h"
#include "core/Fatal.h"

namespace {
constexpr int BoolValueCount = 2;
constexpr std::string_view BoolValueNames[BoolValueCount] = {"true", "false"};
constexpr int VectorPartCount = 2;
constexpr std::string_view VectorPartNames[VectorPartCount] = {"x", "y"};
constexpr int ColorPartCount = 4;
constexpr std::string_view ColorPartNames[ColorPartCount] = {"r", "g", "b",
                                                             "a"};
constexpr int RectPartCount = 4;
constexpr std::string_view RectPartNames[RectPartCount] = {"left", "top",
                                                           "width", "height"};
} // namespace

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

bool zorynth::FieldNameCollector::IsReference(int index) const {
  GetName(index);
  return m_isReference[index];
}

bool zorynth::FieldNameCollector::IsCommand(int index) const {
  GetName(index);
  return m_isCommand[index];
}

int zorynth::FieldNameCollector::GetListCapacity(int index) const {
  GetName(index);
  return m_listCapacities[index];
}

void zorynth::FieldNameCollector::EnumListField(std::string_view name, bool *,
                                                const std::string_view *names,
                                                int count) {
  const int index = Add(name);
  SetEnumValues(index, names, count);
  m_listCapacities[index] = count;
}

void zorynth::FieldNameCollector::TimeListField(std::string_view name,
                                                sf::Time *, int capacity) {
  m_listCapacities[Add(name)] = capacity;
}

int zorynth::FieldNameCollector::GetPartCount(int index) const {
  GetName(index);
  return m_partCounts[index];
}

const std::string_view *
zorynth::FieldNameCollector::GetPartNames(int index) const {
  GetName(index);
  return m_partNames[index];
}

void zorynth::FieldNameCollector::Field(std::string_view name, sf::Vector2f &) {
  SetParts(Add(name), VectorPartNames, VectorPartCount);
}

void zorynth::FieldNameCollector::Field(std::string_view name, sf::Vector2i &) {
  SetParts(Add(name), VectorPartNames, VectorPartCount);
}

void zorynth::FieldNameCollector::Field(std::string_view name, sf::Color &) {
  SetParts(Add(name), ColorPartNames, ColorPartCount);
}

void zorynth::FieldNameCollector::Field(std::string_view name, sf::IntRect &) {
  SetParts(Add(name), RectPartNames, RectPartCount);
}

void zorynth::FieldNameCollector::SetParts(int index,
                                           const std::string_view *names,
                                           int count) {
  m_partNames[index] = names;
  m_partCounts[index] = count;
}

int zorynth::FieldNameCollector::GetEnumValueCount(int index) const {
  GetName(index);
  return m_enumValueCounts[index];
}

std::string_view zorynth::FieldNameCollector::GetEnumValue(int index,
                                                           int value) const {
  if (value < 0 || value >= GetEnumValueCount(index)) {
    Fatal("FieldNameCollector::GetEnumValue: value out of range");
  }
  return m_enumValues[index][value];
}

void zorynth::FieldNameCollector::Field(std::string_view name, bool &) {
  SetEnumValues(Add(name), BoolValueNames, BoolValueCount);
}

void zorynth::FieldNameCollector::EnumField(std::string_view name, int &,
                                            const std::string_view *names,
                                            int count) {
  SetEnumValues(Add(name), names, count);
}

void zorynth::FieldNameCollector::SetEnumValues(int index,
                                                const std::string_view *names,
                                                int count) {
  if (count > MaxEnumValues) {
    Fatal("FieldNameCollector::SetEnumValues: too many enum values");
  }
  for (int value = 0; value < count; value++) {
    m_enumValues[index][value] = names[value];
  }
  m_enumValueCounts[index] = count;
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
  m_isReference[Add(name)] = true;
  return false;
}

int zorynth::FieldNameCollector::Add(std::string_view name, bool isBindable) {
  for (int index = 0; index < m_count; index++) {
    if (m_names[index] == name) {
      m_isBindable[index] = m_isBindable[index] || isBindable;
      return index;
    }
  }
  if (m_count >= MaxFields) {
    Fatal("FieldNameCollector::Add: field capacity exceeded");
  }
  m_names[m_count] = name;
  m_isBindable[m_count] = isBindable;
  m_count++;
  return m_count - 1;
}
