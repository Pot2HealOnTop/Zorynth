#include "yaml/YamlFieldReader.h"
#include "assets/UILayout.h"
#include "core/Entity.h"
#include "core/EntityDirectory.h"
#include "core/GlobalCommandList.h"
#include "data/BindableValue.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceValueType.h"
#include "data/IDataSourceScope.h"
#include "ui/UICommandList.h"
#include "yaml/YamlDocument.h"
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace {
constexpr int MaxColorComponent = 255;
constexpr std::string_view TypeKey = "type";
constexpr std::string_view SourceKey = "source";
constexpr std::string_view FieldKey = "field";
constexpr std::string_view FilterKey = "filter";
constexpr std::string_view EditorValueKey = "editor";
constexpr std::string_view CommandKey = "command";
constexpr std::string_view ParamsKey = "params";

template <typename T> T ParseNumber(zorynth::YamlNode node) {
  const std::string_view text = node.GetScalar();
  T value{};
  const char *end = text.data() + text.size();
  const std::from_chars_result result =
      std::from_chars(text.data(), end, value);
  if (result.ec != std::errc{} || result.ptr != end) {
    node.Fail("expected a number, got '" + std::string(text) + "'");
  }
  return value;
}

float ParseFloat(zorynth::YamlNode node) {
  const float value = ParseNumber<float>(node);
  if (!std::isfinite(value)) {
    node.Fail("expected a finite number");
  }
  return value;
}

int ParseInt(zorynth::YamlNode node) { return ParseNumber<int>(node); }

bool ParseBool(zorynth::YamlNode node) {
  const std::string_view text = node.GetScalar();
  if (text == "true") {
    return true;
  }
  if (text != "false") {
    node.Fail("expected true or false, got '" + std::string(text) + "'");
  }
  return false;
}

void CheckItemCount(zorynth::YamlNode node, int minCount, int maxCount) {
  if (!node.IsSequence()) {
    node.Fail("expected a sequence");
  }
  const int count = node.GetCount();
  if (count < minCount || count > maxCount) {
    node.Fail("expected " + std::to_string(minCount) +
              (minCount == maxCount ? "" : " to " + std::to_string(maxCount)) +
              " values, got " + std::to_string(count));
  }
}

int FindName(zorynth::YamlNode node, const std::string_view *names, int count) {
  const std::string_view text = node.GetScalar();
  for (int entry = 0; entry < count; entry++) {
    if (names[entry] == text) {
      return entry;
    }
  }
  std::string expected;
  for (int entry = 0; entry < count; entry++) {
    expected += (entry == 0 ? "" : ", ") + std::string(names[entry]);
  }
  node.Fail("unknown value '" + std::string(text) + "', expected one of " +
            expected);
}

std::string_view ReadSourceReference(zorynth::YamlNode param) {
  if (param.GetCount() != 1 || param.GetKey(0).GetScalar() != SourceKey) {
    param.Fail("expected {" + std::string(SourceKey) + ": name}");
  }
  const zorynth::YamlNode name = param.GetValue(0);
  if (!name.IsScalar()) {
    name.Fail("expected a data source name");
  }
  return name.GetScalar();
}

zorynth::YamlNode FindCommandName(zorynth::YamlNode call) {
  if (!call.IsMapping()) {
    call.Fail("expected {" + std::string(CommandKey) + ": name, " +
              std::string(ParamsKey) + ": [...]}");
  }
  const int keyCount = call.GetCount();
  for (int index = 0; index < keyCount; index++) {
    const zorynth::YamlNode key = call.GetKey(index);
    if (key.GetScalar() != CommandKey && key.GetScalar() != ParamsKey) {
      key.Fail("unknown key '" + std::string(key.GetScalar()) +
               "', expected '" + std::string(CommandKey) + "' or '" +
               std::string(ParamsKey) + "'");
    }
  }
  const zorynth::YamlNode commandName = call.Find(CommandKey);
  if (!commandName.IsValid() || !commandName.IsScalar()) {
    call.Fail("missing '" + std::string(CommandKey) + "' key");
  }
  return commandName;
}

zorynth::YamlNode FindCommandParams(zorynth::YamlNode call) {
  const zorynth::YamlNode params = call.Find(ParamsKey);
  if (params.IsValid() && !params.IsSequence()) {
    params.Fail("expected a sequence of params");
  }
  return params;
}

std::uint8_t ParseColorComponent(zorynth::YamlNode node) {
  const int value = ParseInt(node);
  if (value < 0 || value > MaxColorComponent) {
    node.Fail("expected a color component between 0 and 255");
  }
  return static_cast<std::uint8_t>(value);
}
} // namespace

zorynth::YamlFieldReader::YamlFieldReader(YamlNode fields, AssetManager &assets,
                                          Handle<Entity> entity,
                                          const EntityDirectory *directory)
    : m_fields(fields), m_assets(assets), m_entity(entity),
      m_directory(directory) {
  if (!m_fields.IsValid()) {
    return;
  }
  if (!m_fields.IsMapping()) {
    m_fields.Fail("expected a mapping of fields");
  }
  if (m_fields.GetCount() > MaxFields) {
    m_fields.Fail("too many fields (max " + std::to_string(MaxFields) + ")");
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name, bool &value) {
  const YamlNode node = Take(name);
  if (node.IsValid()) {
    value = ParseBool(node);
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name, int &value) {
  const YamlNode node = Take(name);
  if (node.IsValid()) {
    value = ParseInt(node);
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name, float &value) {
  const YamlNode node = Take(name);
  if (node.IsValid()) {
    value = ParseFloat(node);
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name,
                                     sf::Vector2f &value) {
  const YamlNode node = Take(name);
  if (node.IsValid()) {
    CheckItemCount(node, 2, 2);
    value = {ParseFloat(node.GetItem(0)), ParseFloat(node.GetItem(1))};
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name,
                                     sf::Vector2i &value) {
  const YamlNode node = Take(name);
  if (node.IsValid()) {
    CheckItemCount(node, 2, 2);
    value = {ParseInt(node.GetItem(0)), ParseInt(node.GetItem(1))};
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name, sf::Angle &value) {
  const YamlNode node = Take(name);
  if (node.IsValid()) {
    value = sf::degrees(ParseFloat(node));
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name, sf::Time &value) {
  const YamlNode node = Take(name);
  if (node.IsValid()) {
    value = sf::seconds(ParseFloat(node));
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name, sf::Color &value) {
  const YamlNode node = Take(name);
  if (!node.IsValid()) {
    return;
  }
  CheckItemCount(node, 3, 4);
  const bool hasAlpha = node.GetCount() == 4;
  value = {ParseColorComponent(node.GetItem(0)),
           ParseColorComponent(node.GetItem(1)),
           ParseColorComponent(node.GetItem(2)),
           hasAlpha ? ParseColorComponent(node.GetItem(3))
                    : static_cast<std::uint8_t>(MaxColorComponent)};
}

void zorynth::YamlFieldReader::Field(std::string_view name,
                                     sf::IntRect &value) {
  const YamlNode node = Take(name);
  if (node.IsValid()) {
    CheckItemCount(node, 4, 4);
    value = {{ParseInt(node.GetItem(0)), ParseInt(node.GetItem(1))},
             {ParseInt(node.GetItem(2)), ParseInt(node.GetItem(3))}};
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name,
                                     std::string &value) {
  const YamlNode node = Take(name);
  if (node.IsValid()) {
    value = node.GetScalar();
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name,
                                     UICommandList &value) {
  const YamlNode node = Take(name);
  if (!node.IsValid()) {
    return;
  }
  value.Clear();
  if (!node.IsSequence()) {
    ReadCommandCall(node, value);
    return;
  }
  const int count = node.GetCount();
  if (count > UICommandList::MaxCalls) {
    node.Fail("too many command calls (max " +
              std::to_string(UICommandList::MaxCalls) + ")");
  }
  for (int index = 0; index < count; index++) {
    ReadCommandCall(node.GetItem(index), value);
  }
}

void zorynth::YamlFieldReader::Field(std::string_view name,
                                     std::unique_ptr<UICommandList> &value) {
  if (!Take(name).IsValid()) {
    return;
  }
  if (value == nullptr) {
    value = std::make_unique<UICommandList>();
  }
  Field(name, *value);
}

void zorynth::YamlFieldReader::Field(std::string_view name,
                                     GlobalCommandList &value) {
  const YamlNode node = Take(name);
  if (!node.IsValid()) {
    return;
  }
  value.Clear();
  if (!node.IsSequence()) {
    ReadGlobalCommandCall(node, value);
    return;
  }
  const int count = node.GetCount();
  if (count > GlobalCommandList::MaxCalls) {
    node.Fail("too many command calls (max " +
              std::to_string(GlobalCommandList::MaxCalls) + ")");
  }
  for (int index = 0; index < count; index++) {
    ReadGlobalCommandCall(node.GetItem(index), value);
  }
}

zorynth::FieldVisitor::BindingFieldKind zorynth::YamlFieldReader::BindingField(
    std::string_view name, std::string &sourceName, std::string &fieldName,
    std::string &filterName, DataSourceTypeId valueType) {
  m_bindingEditorValue = {};
  const YamlNode node = Take(name);
  if (!node.IsValid()) {
    return BindingFieldKind::Absent;
  }
  if (!node.IsMapping()) {
    return BindingFieldKind::Value;
  }
  YamlFieldReader binding(node, m_assets);
  binding.Field(SourceKey, sourceName);
  binding.Field(FieldKey, fieldName);
  binding.Field(FilterKey, filterName);
  m_bindingEditorValue = binding.Take(EditorValueKey);
  binding.CheckAllFieldsRead();
  if (sourceName.empty()) {
    node.Fail("missing '" + std::string(SourceKey) + "' key");
  }
  const std::string error = FindBindingError(sourceName, fieldName, filterName,
                                             valueType, m_dataSourceScope);
  if (!error.empty()) {
    node.Fail(error);
  }
  return BindingFieldKind::Source;
}

zorynth::FieldVisitor *zorynth::YamlFieldReader::BeginBindingEditorValue() {
  if (!m_bindingEditorValue.IsValid()) {
    return nullptr;
  }
  m_bindingEditorValueReader = std::make_unique<YamlFieldReader>(
      SingleValue{}, m_bindingEditorValue, m_assets);
  return m_bindingEditorValueReader.get();
}

zorynth::FieldVisitor *
zorynth::YamlFieldReader::BeginObject(std::string_view name, int &typeIndex,
                                      const std::string_view *typeNames,
                                      int typeCount) {
  const YamlNode node = Take(name);
  if (!node.IsValid()) {
    return nullptr;
  }
  m_object =
      std::make_unique<YamlFieldReader>(node, m_assets, m_entity, m_directory);
  m_object->SetDataSourceScope(m_dataSourceScope);
  const YamlNode typeNode = m_object->Take(TypeKey);
  if (typeNode.IsValid()) {
    typeIndex = FindName(typeNode, typeNames, typeCount);
  } else if (typeIndex < 0) {
    node.Fail("missing '" + std::string(TypeKey) + "' key");
  }
  return m_object.get();
}

void zorynth::YamlFieldReader::EndObject() {
  m_object->CheckAllFieldsRead();
  m_object.reset();
}

bool zorynth::YamlFieldReader::BeginObjectList(std::string_view name,
                                               int &count, int capacity) {
  m_list = Take(name);
  if (!m_list.IsValid()) {
    return false;
  }
  CheckItemCount(m_list, 0, capacity);
  count = m_list.GetCount();
  return true;
}

zorynth::FieldVisitor &zorynth::YamlFieldReader::BeginListItem(int index) {
  const YamlNode item = m_list.GetItem(index);
  if (!item.IsMapping()) {
    item.Fail("expected a mapping");
  }
  m_object =
      std::make_unique<YamlFieldReader>(item, m_assets, m_entity, m_directory);
  m_object->SetDataSourceScope(m_dataSourceScope);
  return *m_object;
}

void zorynth::YamlFieldReader::EnumListField(std::string_view name, bool *isSet,
                                             const std::string_view *names,
                                             int count) {
  const YamlNode node = Take(name);
  if (!node.IsValid()) {
    return;
  }
  if (!node.IsSequence()) {
    node.Fail("expected a sequence");
  }
  for (int entry = 0; entry < count; entry++) {
    isSet[entry] = false;
  }
  const int itemCount = node.GetCount();
  for (int item = 0; item < itemCount; item++) {
    isSet[FindName(node.GetItem(item), names, count)] = true;
  }
}

void zorynth::YamlFieldReader::TimeListField(std::string_view name,
                                             sf::Time *values, int capacity) {
  const YamlNode node = Take(name);
  if (!node.IsValid()) {
    return;
  }
  CheckItemCount(node, 0, capacity);
  const int count = node.GetCount();
  for (int index = 0; index < capacity; index++) {
    values[index] = index < count ? sf::seconds(ParseFloat(node.GetItem(index)))
                                  : sf::Time::Zero;
  }
}

bool zorynth::YamlFieldReader::ComponentField(
    std::string_view name, bool (*isInstance)(const Component &component),
    Handle<Component> &component) {
  const YamlNode node = Take(name);
  if (!node.IsValid()) {
    return false;
  }
  const Handle<Entity> entity = FindReferencedEntity(node);
  Handle<Component> found[Entity::MaxComponents];
  const std::size_t foundCount = entity.Get().FindComponents(isInstance, found);
  if (foundCount == 0) {
    node.Fail("the referenced entity has no component of the type of '" +
              std::string(name) + "'");
  }
  if (foundCount > 1) {
    node.Fail("the referenced entity has several components of the type of '" +
              std::string(name) + "', the reference is ambiguous");
  }
  component = found[0];
  return true;
}

zorynth::Handle<zorynth::Entity>
zorynth::YamlFieldReader::FindReferencedEntity(YamlNode reference) const {
  const std::string_view id = reference.GetScalar();
  if (id == SelfReference) {
    if (!m_entity.IsValid()) {
      reference.Fail("component references are only allowed in entities");
    }
    return m_entity;
  }
  if (m_directory == nullptr) {
    reference.Fail("references to other entities are only allowed in "
                   "scenes, expected '" +
                   std::string(SelfReference) + "'");
  }
  const Handle<Entity> entity = m_directory->Find(id);
  if (!entity.IsValid()) {
    reference.Fail("unknown entity '" + std::string(id) + "' in this scene");
  }
  return entity;
}

void zorynth::YamlFieldReader::ReadCommandCall(YamlNode call,
                                               UICommandList &list) {
  const YamlNode commandName = FindCommandName(call);
  const UICommand *command = UICommand::Find(commandName.GetScalar());
  if (command == nullptr &&
      GlobalCommand::Find(commandName.GetScalar()) != nullptr) {
    ReadGlobalCommandCall(call, list.GetGlobalCalls());
    return;
  }
  if (command == nullptr) {
    commandName.Fail("unknown command '" +
                     std::string(commandName.GetScalar()) + "'");
  }
  const YamlNode params = FindCommandParams(call);
  const int paramCount = params.IsValid() ? params.GetCount() : 0;
  if (paramCount != command->GetParamCount()) {
    call.Fail("command '" + std::string(command->GetName()) + "' takes " +
              std::to_string(command->GetParamCount()) + " params, got " +
              std::to_string(paramCount));
  }
  list.AddCall(*command);
  for (int index = 0; index < paramCount; index++) {
    ReadCommandParam(params.GetItem(index), command->GetParam(index), list);
  }
}

void zorynth::YamlFieldReader::ReadCommandParam(YamlNode param,
                                                const UICommandParam &expected,
                                                UICommandList &list) {
  if (expected.Kind == UICommandParamKind::Sources) {
    ReadPassedSources(param, list);
    return;
  }
  if (expected.Kind == UICommandParamKind::Element) {
    CheckElementName(param);
    list.AddElementParam(param.GetScalar());
    return;
  }
  if (param.IsMapping()) {
    const std::string_view sourceName = ReadSourceReference(param);
    const std::string error =
        expected.Kind == UICommandParamKind::Write
            ? FindWritableSourceError(sourceName, expected.ValueType,
                                      m_dataSourceScope)
            : FindBindingError(sourceName, {}, {}, expected.ValueType,
                               m_dataSourceScope);
    if (!error.empty()) {
      param.Fail(error);
    }
    list.AddSourceParam(sourceName);
    return;
  }
  if (expected.Kind == UICommandParamKind::Write) {
    param.Fail("this param is written, expected {" + std::string(SourceKey) +
               ": name}");
  }
  const DataSourceValueType *type =
      DataSourceValueType::FindByValueType(expected.ValueType);
  if (type == nullptr) {
    param.Fail("this param has no value type with a name, expected {" +
               std::string(SourceKey) + ": name}");
  }
  YamlFieldReader valueReader(SingleValue{}, param, m_assets);
  list.AddValueParam(type->CreateValue(valueReader, CommandKey));
}

void zorynth::YamlFieldReader::ReadGlobalCommandCall(YamlNode call,
                                                     GlobalCommandList &list) {
  const YamlNode commandName = FindCommandName(call);
  const GlobalCommand *command = GlobalCommand::Find(commandName.GetScalar());
  if (command == nullptr) {
    commandName.Fail("unknown global command '" +
                     std::string(commandName.GetScalar()) + "'");
  }
  int writtenParamCount = 0;
  for (int index = 0; index < command->GetParamCount(); index++) {
    if (command->GetParam(index).Kind != GlobalCommandParamKind::Context) {
      writtenParamCount++;
    }
  }
  const YamlNode params = FindCommandParams(call);
  const int paramCount = params.IsValid() ? params.GetCount() : 0;
  if (paramCount != writtenParamCount) {
    call.Fail("command '" + std::string(command->GetName()) + "' takes " +
              std::to_string(writtenParamCount) + " params, got " +
              std::to_string(paramCount));
  }
  list.AddCall(*command);
  int paramIndex = 0;
  for (int index = 0; index < command->GetParamCount(); index++) {
    const GlobalCommandParam &expected = command->GetParam(index);
    if (expected.Kind == GlobalCommandParamKind::Context) {
      list.AddContextParam();
      continue;
    }
    ReadGlobalCommandParam(params.GetItem(paramIndex), expected, list);
    paramIndex++;
  }
}

void zorynth::YamlFieldReader::ReadGlobalCommandParam(
    YamlNode param, const GlobalCommandParam &expected,
    GlobalCommandList &list) {
  if (param.IsMapping()) {
    const std::string_view sourceName = ReadSourceReference(param);
    const std::string error =
        expected.Kind == GlobalCommandParamKind::Write
            ? FindWritableSourceError(sourceName, expected.ValueType,
                                      m_dataSourceScope)
            : FindBindingError(sourceName, {}, {}, expected.ValueType,
                               m_dataSourceScope);
    if (!error.empty()) {
      param.Fail(error);
    }
    list.AddSourceParam(sourceName);
    return;
  }
  if (expected.Kind == GlobalCommandParamKind::Write) {
    param.Fail("this param is written, expected {" + std::string(SourceKey) +
               ": name}");
  }
  const DataSourceValueType *type =
      DataSourceValueType::FindByValueType(expected.ValueType);
  if (type == nullptr) {
    param.Fail("this param has no value type with a name, expected {" +
               std::string(SourceKey) + ": name}");
  }
  YamlFieldReader valueReader(SingleValue{}, param, m_assets);
  list.AddValueParam(type->CreateValue(valueReader, CommandKey));
}

void zorynth::YamlFieldReader::ReadPassedSources(YamlNode sources,
                                                 UICommandList &list) const {
  if (!sources.IsMapping()) {
    sources.Fail("expected a mapping {passed name: data source name}");
  }
  const int count = sources.GetCount();
  if (count > UIPassedSources::MaxSources) {
    sources.Fail("too many passed sources (max " +
                 std::to_string(UIPassedSources::MaxSources) + ")");
  }
  list.AddSourcesParam();
  for (int index = 0; index < count; index++) {
    const YamlNode name = sources.GetKey(index);
    const YamlNode sourceName = sources.GetValue(index);
    if (!DataSourceDeclaration::IsValidName(name.GetScalar())) {
      name.Fail("data source name must be lowercase letters, digits, '_' "
                "or '.'");
    }
    if (!sourceName.IsScalar()) {
      sourceName.Fail("expected a data source name");
    }
    const bool isLocal =
        m_dataSourceScope != nullptr &&
        m_dataSourceScope->FindLocalType(sourceName.GetScalar()) != nullptr;
    if (!isLocal &&
        DataSourceDeclaration::Find(sourceName.GetScalar()) == nullptr) {
      sourceName.Fail("unknown data source '" +
                      std::string(sourceName.GetScalar()) + "'");
    }
    list.AddPassedSource(name.GetScalar(), sourceName.GetScalar());
  }
}

void zorynth::YamlFieldReader::CheckElementName(YamlNode name) const {
  if (!name.IsScalar()) {
    name.Fail("expected '" + std::string(UICommandList::SelfReference) +
              "' or an element id");
  }
  const std::string_view text = name.GetScalar();
  if (text == UICommandList::SelfReference) {
    return;
  }
  if (m_uiLayout == nullptr) {
    name.Fail("element ids can only be used in a UI asset, use '" +
              std::string(UICommandList::SelfReference) + "'");
  }
  if (!m_uiLayout->HasId(text)) {
    name.Fail("unknown element '" + std::string(text) + "'");
  }
}

void zorynth::YamlFieldReader::AssetField(std::string_view name,
                                          std::uint64_t &key,
                                          AssetTypeId type) {
  const YamlNode node = Take(name);
  if (!node.IsValid()) {
    return;
  }
  const std::string_view path = node.GetScalar();
  const std::uint64_t found = m_assets.FindKeyByPath(path, type);
  if (found == AssetKey<Asset>::NullValue) {
    node.Fail("unknown asset '" + std::string(path) +
              "' for this field, check the path and the asset type");
  }
  key = found;
}

void zorynth::YamlFieldReader::EnumField(std::string_view name, int &index,
                                         const std::string_view *names,
                                         int count) {
  const YamlNode node = Take(name);
  if (node.IsValid()) {
    index = FindName(node, names, count);
  }
}

zorynth::YamlFieldReader::YamlFieldReader(SingleValue, YamlNode value,
                                          AssetManager &assets)
    : m_fields(value), m_assets(assets), m_isSingleValue(true) {}

void zorynth::YamlFieldReader::CheckAllFieldsRead() {
  m_lastFieldName = {};
  m_lastField = {};
  if (!m_fields.IsValid() || m_isSingleValue) {
    return;
  }
  const int count = m_fields.GetCount();
  for (int index = 0; index < count; index++) {
    if (!m_isRead[index]) {
      const YamlNode key = m_fields.GetKey(index);
      key.Fail("unknown field '" + std::string(key.GetScalar()) + "'");
    }
  }
}

zorynth::YamlNode zorynth::YamlFieldReader::Take(std::string_view name) {
  m_lastFieldName = name;
  m_lastField = {};
  if (!m_fields.IsValid()) {
    return {};
  }
  if (m_isSingleValue) {
    m_lastField = m_fields;
    return m_lastField;
  }
  const int count = m_fields.GetCount();
  for (int index = 0; index < count; index++) {
    if (m_fields.GetKey(index).GetScalar() == name) {
      m_isRead[index] = true;
      m_lastField = m_fields.GetValue(index);
      return m_lastField;
    }
  }
  return {};
}

void zorynth::YamlFieldReader::PrintContext() const {
  const YamlNode node = m_lastField.IsValid() ? m_lastField : m_fields;
  if (!node.IsValid()) {
    return;
  }
  const std::string_view path = node.GetDocument().GetPath();
  std::fprintf(stderr, "  while reading %.*s:%d:%d",
               static_cast<int>(path.size()), path.data(), node.GetLine(),
               node.GetColumn());
  if (!m_lastFieldName.empty()) {
    std::fprintf(stderr, ", near field '%.*s'",
                 static_cast<int>(m_lastFieldName.size()),
                 m_lastFieldName.data());
  }
  std::fprintf(stderr, "\n");
}
