#include "core/FieldNameCollector.h"
#include "core/Fatal.h"
#include <format>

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

bool zorynth::FieldNameCollector::IsColor(int index) const {
  GetName(index);
  return m_isColor[index];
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

int zorynth::FieldNameCollector::GetDepth(int index) const {
  GetName(index);
  return m_depths[index];
}

bool zorynth::FieldNameCollector::IsObjectList(int index) const {
  GetName(index);
  return m_isObjectList[index];
}

bool zorynth::FieldNameCollector::IsObject(int index) const {
  GetName(index);
  return m_isObject[index];
}

std::string_view zorynth::FieldNameCollector::GetObjectType(int index) const {
  GetName(index);
  return m_objectTypes[index];
}

zorynth::FieldVisitor *
zorynth::FieldNameCollector::BeginItemFields(std::string_view name,
                                             int capacity) {
  if (m_depth >= MaxDepth) {
    Fatal("FieldNameCollector::BeginItemFields: lists nested too deeply");
  }
  const int index = Add(name);
  m_listCapacities[index] = capacity;
  m_isObjectList[index] = true;
  EnterScope();
  return this;
}

zorynth::FieldVisitor *zorynth::FieldNameCollector::BeginObjectFields(
    std::string_view name, const std::string_view *typeNames, int typeCount) {
  if (m_depth >= MaxDepth) {
    Fatal("FieldNameCollector::BeginObjectFields: objects nested too deeply");
  }
  m_isObject[Add(name)] = true;
  EnterScope();
  SetEnumValues(Add(ObjectTypeKey), typeNames, typeCount);
  return this;
}

void zorynth::FieldNameCollector::EnterScope() {
  m_scopeStarts[m_depth] = m_scopeStart;
  m_scopeObjectTypes[m_depth] = m_objectType;
  m_depth++;
  m_scopeStart = m_count;
  m_objectType = {};
}

void zorynth::FieldNameCollector::EndObject() {
  if (m_depth <= 0) {
    Fatal("FieldNameCollector::EndObject: no object to end");
  }
  m_depth--;
  m_scopeStart = m_scopeStarts[m_depth];
  m_objectType = m_scopeObjectTypes[m_depth];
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

const std::string &zorynth::FieldNameCollector::GetDefaultPart(int index,
                                                               int part) const {
  if (part < 0 || part >= GetPartCount(index)) {
    Fatal("FieldNameCollector::GetDefaultPart: part out of range");
  }
  return m_defaultParts[index][part];
}

void zorynth::FieldNameCollector::Field(std::string_view name,
                                        sf::Vector2f &value) {
  const int index = Add(name);
  SetParts(index, VectorPartNames, VectorPartCount);
  const float values[VectorPartCount] = {value.x, value.y};
  SetDefaultParts(index, values);
}

void zorynth::FieldNameCollector::Field(std::string_view name,
                                        sf::Vector2i &value) {
  const int index = Add(name);
  SetParts(index, VectorPartNames, VectorPartCount);
  const int values[VectorPartCount] = {value.x, value.y};
  SetDefaultParts(index, values);
}

void zorynth::FieldNameCollector::Field(std::string_view name,
                                        sf::Color &value) {
  const int index = Add(name);
  SetParts(index, ColorPartNames, ColorPartCount);
  m_isColor[index] = true;
  const int values[ColorPartCount] = {value.r, value.g, value.b, value.a};
  SetDefaultParts(index, values);
}

void zorynth::FieldNameCollector::Field(std::string_view name,
                                        sf::IntRect &value) {
  const int index = Add(name);
  SetParts(index, RectPartNames, RectPartCount);
  const int values[RectPartCount] = {value.position.x, value.position.y,
                                     value.size.x, value.size.y};
  SetDefaultParts(index, values);
}

void zorynth::FieldNameCollector::SetDefaultParts(int index,
                                                  const int *values) {
  for (int part = 0; part < m_partCounts[index]; part++) {
    m_defaultParts[index][part] = std::to_string(values[part]);
  }
}

void zorynth::FieldNameCollector::SetDefaultParts(int index,
                                                  const float *values) {
  for (int part = 0; part < m_partCounts[index]; part++) {
    m_defaultParts[index][part] = std::format("{}", values[part]);
  }
}

void zorynth::FieldNameCollector::SetParts(int index,
                                           const std::string_view *names,
                                           int count) {
  if (count > MaxParts) {
    Fatal("FieldNameCollector::SetParts: too many parts");
  }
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
  for (int index = m_scopeStart; index < m_count; index++) {
    if (m_names[index] == name && m_depths[index] == m_depth &&
        m_objectTypes[index] == m_objectType) {
      m_isBindable[index] = m_isBindable[index] || isBindable;
      return index;
    }
  }
  if (m_count >= MaxFields) {
    Fatal("FieldNameCollector::Add: field capacity exceeded");
  }
  m_names[m_count] = name;
  m_isBindable[m_count] = isBindable;
  m_depths[m_count] = m_depth;
  m_objectTypes[m_count] = m_objectType;
  m_count++;
  return m_count - 1;
}
