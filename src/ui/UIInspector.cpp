#include "ui/UIInspector.h"
#include "core/Fatal.h"
#include "core/FieldNameCollector.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceFilter.h"
#include "ui/UIButton.h"
#include "ui/UICommand.h"
#include "ui/UIContextMenu.h"
#include "ui/UIElementType.h"
#include "ui/UIPanel.h"
#include "ui/UISourceList.h"
#include "ui/UISuggestionList.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"
#include "yaml/YamlDocument.h"
#include <SFML/Window/Clipboard.hpp>
#include <charconv>
#include <string>

namespace {
REGISTER_UI_ELEMENT(UIInspector);

enum ContextAction { CopyValueAction, PasteValueAction, ResetValueAction };

constexpr char FilterSeparatorCharacter = '|';
constexpr int SourcePart = 0;
constexpr int FilterPart = 1;
constexpr int BindingPartCount = 2;
constexpr char HexPrefix = '#';
constexpr int HexBase = 16;
constexpr int HexDigitsPerComponent = 2;
constexpr int ColorComponentCount = 4;
constexpr int OpaqueComponentCount = 3;
constexpr int OpaqueAlpha = 255;

bool ParseHexComponents(std::string_view text, int *components) {
  if (!text.empty() && text.front() == HexPrefix) {
    text.remove_prefix(1);
  }
  const int count = static_cast<int>(text.size()) / HexDigitsPerComponent;
  if (text.size() % HexDigitsPerComponent != 0 ||
      (count != OpaqueComponentCount && count != ColorComponentCount)) {
    return false;
  }
  components[ColorComponentCount - 1] = OpaqueAlpha;
  for (int index = 0; index < count; index++) {
    const char *begin = text.data() + index * HexDigitsPerComponent;
    const char *end = begin + HexDigitsPerComponent;
    const std::from_chars_result result =
        std::from_chars(begin, end, components[index], HexBase);
    if (result.ec != std::errc() || result.ptr != end) {
      return false;
    }
  }
  return true;
}

std::string FormatHexComponent(int component) {
  constexpr std::string_view Digits = "0123456789ABCDEF";
  return {Digits[static_cast<std::size_t>(component / HexBase % HexBase)],
          Digits[static_cast<std::size_t>(component % HexBase)]};
}

std::string_view TrimSpaces(std::string_view text) {
  while (!text.empty() && text.front() == ' ') {
    text.remove_prefix(1);
  }
  while (!text.empty() && text.back() == ' ') {
    text.remove_suffix(1);
  }
  return text;
}
} // namespace

void zorynth::UIInspector::Describe(FieldVisitor &visitor) {
  UIScrollView::Describe(visitor);
  visitor.Field("font", m_font);
  int characterSize = static_cast<int>(m_characterSize);
  visitor.Field("character_size", characterSize);
  if (characterSize <= 0) {
    Fatal("UIInspector::Describe: character size must be positive");
  }
  m_characterSize = static_cast<unsigned>(characterSize);
  visitor.Field("row_height", m_rowHeight);
  if (m_rowHeight <= 0.f) {
    Fatal("UIInspector::Describe: row height must be positive");
  }
  visitor.Field("label_width", m_labelWidth);
  if (m_labelWidth < 0.f) {
    Fatal("UIInspector::Describe: label width must not be negative");
  }
  visitor.Field("on_change", m_onChange);
}

void zorynth::UIInspector::Inspect(YamlDocument &document, YamlNode mapping,
                                   const FieldNameCollector &fields) {
  StartInspecting(document, mapping);
  AddCollectedFields(fields);
  BuildRows();
}

void zorynth::UIInspector::InspectOverride(YamlDocument &document,
                                           YamlNode parent,
                                           std::string_view key,
                                           const FieldNameCollector &fields,
                                           const YamlNode *inherited,
                                           int inheritedCount) {
  if (inheritedCount < 0 || inheritedCount > MaxInheritedMappings) {
    Fatal("UIInspector::InspectOverride: invalid inherited mapping count");
  }
  const YamlNode previous = m_lastInspectedMapping;
  StartInspecting(document, parent);
  m_mapping = parent.Find(key);
  if (m_mapping.IsValid() && !m_mapping.IsMapping()) {
    Fatal("UIInspector::InspectOverride: '" + std::string(key) +
          "' is not a mapping");
  }
  m_isReinspecting = m_mapping.IsValid() && m_mapping == previous;
  m_lastInspectedMapping = m_mapping;
  m_entriesParent = parent;
  m_entriesKey = key;
  for (int index = 0; index < inheritedCount; index++) {
    m_inheritedMappings[index] = inherited[index];
  }
  m_inheritedCount = inheritedCount;
  AddCollectedFields(fields);
  BuildRows();
}

void zorynth::UIInspector::AddCollectedFields(
    const FieldNameCollector &fields) {
  for (int index = 0; index < fields.GetCount(); index++) {
    AddInspectedField(fields.GetName(index), fields.IsBindable(index));
    m_fieldDepths[m_inspectedFieldCount - 1] = fields.GetDepth(index);
    m_isInspectedObjectList[m_inspectedFieldCount - 1] =
        fields.IsObjectList(index);
    m_isInspectedObject[m_inspectedFieldCount - 1] = fields.IsObject(index);
    m_objectTypes[m_inspectedFieldCount - 1] = fields.GetObjectType(index);
    SetValueChoices(m_inspectedFieldCount - 1, fields, index);
    m_isInspectedReference[m_inspectedFieldCount - 1] =
        fields.IsReference(index);
    m_isInspectedCommand[m_inspectedFieldCount - 1] = fields.IsCommand(index);
    m_isInspectedColor[m_inspectedFieldCount - 1] = fields.IsColor(index);
    SetListCapacity(m_inspectedFieldCount - 1, fields.GetListCapacity(index));
    SetParts(m_inspectedFieldCount - 1, fields.GetPartNames(index),
             fields.GetPartCount(index));
    for (int part = 0; part < fields.GetPartCount(index); part++) {
      m_defaultParts[m_inspectedFieldCount - 1][part] =
          fields.GetDefaultPart(index, part);
    }
  }
}

void zorynth::UIInspector::InspectKeys(YamlDocument &document,
                                       YamlNode mapping) {
  StartInspecting(document, mapping);
  for (int index = 0; index < mapping.GetCount(); index++) {
    AddInspectedField(std::string(mapping.GetKey(index).GetScalar()), false);
  }
  BuildRows();
}

void zorynth::UIInspector::SetSourceChoices(const UISourceList &sources) {
  m_sourceChoiceCount = 0;
  for (int index = 0;
       index < sources.GetCount() && m_sourceChoiceCount < MaxSourceChoices;
       index++) {
    m_sourceChoices[m_sourceChoiceCount] = sources.GetName(index);
    m_sourceChoiceCount++;
  }
}

void zorynth::UIInspector::SetReferenceChoices(const std::string *entityIds,
                                               int count) {
  if (count < 0 || count > MaxReferenceChoices) {
    Fatal("UIInspector::SetReferenceChoices: invalid entity count");
  }
  for (int index = 0; index < count; index++) {
    m_referenceChoices[index] = entityIds[index];
  }
  m_referenceChoiceCount = count;
}

void zorynth::UIInspector::InspectEntries(YamlDocument &document,
                                          YamlNode parent, std::string_view key,
                                          const UISourceList &names) {
  StartInspecting(document, parent);
  m_mapping = parent.Find(key);
  if (m_mapping.IsValid() && !m_mapping.IsMapping()) {
    Fatal("UIInspector::InspectEntries: '" + std::string(key) +
          "' is not a mapping");
  }
  m_entriesParent = parent;
  m_entriesKey = key;
  for (int index = 0; index < names.GetCount(); index++) {
    AddInspectedField(names.GetName(index), false);
  }
  BuildRows();
}

void zorynth::UIInspector::StartInspecting(YamlDocument &document,
                                           YamlNode mapping) {
  if (!mapping.IsValid() || !mapping.IsMapping() ||
      &mapping.GetDocument() != &document) {
    Fatal("UIInspector::Inspect: expected a mapping of the document");
  }
  if (!m_font.IsValid()) {
    Fatal("UIInspector::Inspect: font is not set");
  }
  m_document = &document;
  m_isReinspecting = mapping == m_lastInspectedMapping;
  m_lastInspectedMapping = mapping;
  m_mapping = mapping;
  m_entriesParent = {};
  m_entriesKey.clear();
  m_inheritedCount = 0;
  m_sourceChoiceCount = 0;
  m_referenceChoiceCount = 0;
  m_inspectedFieldCount = 0;
  m_templateCount = 0;
}

void zorynth::UIInspector::AddInspectedField(const std::string &name,
                                             bool isBindable) {
  if (m_inspectedFieldCount >= MaxRows) {
    Fatal("UIInspector::Inspect: too many fields");
  }
  const bool hasKeptFold =
      m_isReinspecting && m_inspectedNames[m_inspectedFieldCount] == name;
  m_inspectedNames[m_inspectedFieldCount] = name;
  m_isInspectedBindable[m_inspectedFieldCount] = isBindable;
  m_isInspectedReference[m_inspectedFieldCount] = false;
  m_isInspectedCommand[m_inspectedFieldCount] = false;
  m_isInspectedColor[m_inspectedFieldCount] = false;
  m_valueChoiceCounts[m_inspectedFieldCount] = 0;
  m_listCapacities[m_inspectedFieldCount] = 0;
  m_hasKeptFold[m_inspectedFieldCount] = hasKeptFold;
  if (!hasKeptFold) {
    m_isCollapsed[m_inspectedFieldCount] = true;
  }
  m_partNames[m_inspectedFieldCount] = nullptr;
  m_partCounts[m_inspectedFieldCount] = 0;
  m_fieldDepths[m_inspectedFieldCount] = 0;
  m_isInspectedObjectList[m_inspectedFieldCount] = false;
  m_isInspectedObject[m_inspectedFieldCount] = false;
  m_objectTypes[m_inspectedFieldCount] = {};
  m_fieldTemplates[m_inspectedFieldCount] = m_inspectedFieldCount;
  m_fieldMappings[m_inspectedFieldCount] = {};
  m_inspectedFieldCount++;
  m_templateCount = m_inspectedFieldCount;
}

int zorynth::UIInspector::InstantiateField(int fieldTemplate,
                                           YamlNode mapping) {
  if (m_inspectedFieldCount >= MaxRows) {
    return NoEntry;
  }
  const int field = m_inspectedFieldCount;
  const bool hasKeptFold = m_fieldTemplates[field] == fieldTemplate &&
                           m_fieldMappings[field] == mapping;
  const bool isCollapsed = m_isCollapsed[field];
  CopyField(fieldTemplate, field);
  m_fieldTemplates[field] = fieldTemplate;
  m_fieldMappings[field] = mapping;
  if (hasKeptFold) {
    m_isCollapsed[field] = isCollapsed;
  }
  m_inspectedFieldCount++;
  return field;
}

void zorynth::UIInspector::CopyField(int from, int to) {
  m_inspectedNames[to] = m_inspectedNames[from];
  m_isInspectedBindable[to] = m_isInspectedBindable[from];
  m_isInspectedReference[to] = m_isInspectedReference[from];
  m_isInspectedCommand[to] = m_isInspectedCommand[from];
  m_isInspectedColor[to] = m_isInspectedColor[from];
  m_valueChoiceCounts[to] = m_valueChoiceCounts[from];
  for (int choice = 0; choice < m_valueChoiceCounts[from]; choice++) {
    m_valueChoices[to][choice] = m_valueChoices[from][choice];
  }
  m_listCapacities[to] = m_listCapacities[from];
  m_isCollapsed[to] = m_isCollapsed[from];
  m_hasKeptFold[to] = m_hasKeptFold[from];
  m_partNames[to] = m_partNames[from];
  m_partCounts[to] = m_partCounts[from];
  for (int part = 0; part < MaxParts; part++) {
    m_defaultParts[to][part] = m_defaultParts[from][part];
  }
  m_fieldDepths[to] = m_fieldDepths[from];
  m_isInspectedObjectList[to] = m_isInspectedObjectList[from];
  m_isInspectedObject[to] = m_isInspectedObject[from];
  m_objectTypes[to] = m_objectTypes[from];
}

bool zorynth::UIInspector::IsShownForType(int field, YamlNode object) const {
  if (m_objectTypes[field].empty()) {
    return true;
  }
  const YamlNode type = object.Find(FieldNameCollector::ObjectTypeKey);
  return type.IsValid() && type.IsScalar() &&
         type.GetScalar() == m_objectTypes[field];
}

std::string zorynth::UIInspector::FindIndent(int field) const {
  std::string indent;
  for (int depth = 0; depth < m_fieldDepths[field]; depth++) {
    indent += EntryIndent;
  }
  return indent;
}

void zorynth::UIInspector::SetParts(int field, const std::string_view *names,
                                    int count) {
  if (count < 0 || count > MaxParts || (count > 0 && names == nullptr)) {
    Fatal("UIInspector::SetParts: invalid part names");
  }
  m_partNames[field] = names;
  m_partCounts[field] = count;
}

bool zorynth::UIInspector::IsFoldable(int field) const {
  return m_listCapacities[field] > 0 || IsComposite(field) ||
         IsStructured(field) || m_isInspectedObject[field];
}

int zorynth::UIInspector::CountShownEntries(int field) const {
  if (IsStructured(field)) {
    return CountStructureParts(field);
  }
  if (IsComposite(field)) {
    return m_partCounts[field] + (m_isInspectedColor[field] ? 1 : 0);
  }
  return CountListEntries(field);
}

void zorynth::UIInspector::ShowFoldMarker(int row) {
  const int field = m_rowFields[row];
  m_labels[row].Get().SetString(
      FindIndent(field) +
      std::string(m_isCollapsed[field] ? CollapsedPrefix : ExpandedPrefix) +
      m_inspectedNames[field]);
}

void zorynth::UIInspector::ToggleFold(int row) {
  if (IsRowPending(row)) {
    ApplyRow(row);
  }
  const int field = m_rowFields[row];
  m_isCollapsed[field] = !m_isCollapsed[field];
  BuildRows();
}

void zorynth::UIInspector::SetListCapacity(int field, int capacity) {
  if (capacity < 0) {
    Fatal("UIInspector::SetListCapacity: negative capacity");
  }
  m_listCapacities[field] = capacity;
  if (capacity > 0 && !m_hasKeptFold[field]) {
    m_isCollapsed[field] = false;
  }
}

void zorynth::UIInspector::BuildRows() {
  m_inspectedFieldCount = m_templateCount;
  int remainingFields = 0;
  for (int field = 0; field < m_templateCount; field++) {
    remainingFields += m_fieldDepths[field] == 0 ? 1 : 0;
  }
  int row = 0;
  for (int field = 0; field < m_templateCount; field++) {
    if (m_fieldDepths[field] > 0) {
      continue;
    }
    remainingFields--;
    row = ShowFieldRows(field, row, MaxRows - remainingFields);
  }
  FinishInspecting(row);
}

int zorynth::UIInspector::ShowFieldRows(int field, int row, int lastRow) {
  if (row >= lastRow) {
    return row;
  }
  while (m_rowCount <= row) {
    AddRow();
  }
  m_rowFields[row] = field;
  m_rowEntries[row] = NoEntry;
  ShowRow(row, m_inspectedNames[field], m_isInspectedBindable[field]);
  if (!IsFoldable(field)) {
    return row + 1;
  }
  ShowFoldMarker(row);
  if (m_listCapacities[field] > 0) {
    m_modeButtons[row].Get().SetVisible(true);
  }
  if (m_isInspectedObjectList[field]) {
    return ShowObjectEntries(field, row + 1, lastRow);
  }
  if (m_isInspectedObject[field]) {
    const YamlNode object = FindStructureValue(field);
    if (m_isCollapsed[field] || !object.IsValid()) {
      return row + 1;
    }
    return ShowItemFields(field, object, row + 1, lastRow);
  }
  return row + 1 + ShowListEntries(field, row + 1, lastRow - row - 1);
}

int zorynth::UIInspector::ShowObjectEntries(int field, int row, int lastRow) {
  const YamlNode list = FindList(field);
  if (m_isCollapsed[field] || !list.IsValid()) {
    return row;
  }
  for (int entry = 0; entry < list.GetCount() && row < lastRow; entry++) {
    while (m_rowCount <= row) {
      AddRow();
    }
    ShowListEntry(row, field, entry);
    m_fields[row].Get().SetVisible(false);
    row++;
    const YamlNode item = list.GetItem(entry);
    if (item.IsMapping()) {
      row = ShowItemFields(field, item, row, lastRow);
    }
  }
  return row;
}

int zorynth::UIInspector::ShowItemFields(int field, YamlNode item, int row,
                                         int lastRow) {
  const int listTemplate = m_fieldTemplates[field];
  const int itemDepth = m_fieldDepths[listTemplate] + 1;
  for (int child = listTemplate + 1;
       child < m_templateCount && m_fieldDepths[child] >= itemDepth; child++) {
    if (m_fieldDepths[child] != itemDepth || !IsShownForType(child, item)) {
      continue;
    }
    const int instance = InstantiateField(child, item);
    if (instance == NoEntry) {
      return row;
    }
    row = ShowFieldRows(instance, row, lastRow);
  }
  return row;
}

int zorynth::UIInspector::ShowListEntries(int field, int firstRow,
                                          int maxRows) {
  if (m_isCollapsed[field]) {
    return 0;
  }
  const int count = CountShownEntries(field);
  int shown = 0;
  while (shown < count && shown < maxRows) {
    while (m_rowCount <= firstRow + shown) {
      AddRow();
    }
    ShowListEntry(firstRow + shown, field, shown);
    shown++;
  }
  return shown;
}

void zorynth::UIInspector::ShowListEntry(int row, int field, int entry) {
  m_rowFields[row] = field;
  m_rowEntries[row] = entry;
  ShowRow(row, m_inspectedNames[field], false);
  if (IsStructured(field)) {
    m_labels[row].Get().SetString(FindIndent(field) + std::string(EntryIndent) +
                                  FormatPartLabel(field, entry));
    return;
  }
  if (IsComposite(field)) {
    const std::string_view label =
        IsHexEntry(field, entry) ? HexPartLabel : m_partNames[field][entry];
    m_labels[row].Get().SetString(FindIndent(field) + std::string(EntryIndent) +
                                  std::string(label));
    return;
  }
  m_labels[row].Get().SetString(FindIndent(field) + std::string(EntryIndent) +
                                "[" + std::to_string(entry) + "]");
  m_modeButtons[row].Get().SetVisible(true);
}

bool zorynth::UIInspector::IsListHeader(int row) const {
  return !IsListEntry(row) && m_listCapacities[m_rowFields[row]] > 0;
}

zorynth::YamlNode zorynth::UIInspector::FindFieldMapping(int field) const {
  return m_fieldDepths[field] > 0 ? m_fieldMappings[field] : m_mapping;
}

zorynth::YamlNode zorynth::UIInspector::FindList(int field) const {
  const YamlNode mapping = FindFieldMapping(field);
  if (!mapping.IsValid()) {
    return {};
  }
  const YamlNode list = mapping.Find(m_inspectedNames[field]);
  return list.IsValid() && list.IsSequence() ? list : YamlNode{};
}

int zorynth::UIInspector::CountListEntries(int field) const {
  const YamlNode list = FindList(field);
  return list.IsValid() ? list.GetCount() : 0;
}

bool zorynth::UIInspector::ResizeList(int field, const std::string &text) {
  int size = 0;
  const char *end = text.data() + text.size();
  const std::from_chars_result result = std::from_chars(text.data(), end, size);
  if (result.ec != std::errc() || result.ptr != end || size < 0 ||
      size > m_listCapacities[field]) {
    return false;
  }
  YamlNode list = FindList(field);
  if (!list.IsValid()) {
    const YamlNode mapping = FindFieldMapping(field);
    if (mapping.Find(m_inspectedNames[field]).IsValid()) {
      return false;
    }
    list = m_document->AddSequence(mapping, m_inspectedNames[field]);
  }
  while (list.GetCount() < size) {
    if (!AppendListEntry(field, list)) {
      return false;
    }
  }
  while (list.GetCount() > size) {
    m_document->RemoveItem(list, list.GetCount() - 1);
  }
  return true;
}

bool zorynth::UIInspector::AppendListEntry(int field, YamlNode list) {
  const std::string entry = FindDefaultEntry(field);
  m_document->AppendScalar(list, entry);
  if (!m_isInspectedObjectList[field]) {
    return true;
  }
  return m_document->SetItemFromText(list, list.GetCount() - 1, entry);
}

std::string zorynth::UIInspector::FindDefaultEntry(int field) const {
  const YamlNode list = FindList(field);
  if (list.IsValid() && list.GetCount() > 0) {
    return m_document->FormatInline(list.GetItem(list.GetCount() - 1));
  }
  if (m_valueChoiceCounts[field] > 0) {
    return std::string(m_valueChoices[field][0]);
  }
  if (m_isInspectedObjectList[field]) {
    return std::string(DefaultObjectEntry);
  }
  return std::string(DefaultListEntry);
}

bool zorynth::UIInspector::OnContextClick(UIElement &target,
                                          sf::Vector2f point) {
  const int row = FindRowOf(target);
  if (row < 0 || m_document == nullptr) {
    return false;
  }
  const Handle<UIContextMenu> menu = UIContextMenu::FindFrom(*this);
  if (!menu.IsValid()) {
    return false;
  }
  m_contextRow = row;
  menu.Get().Open(point, HandleOf<ZObject>(*this));
  menu.Get().AddAction(CopyValueLabel);
  menu.Get().AddAction(PasteValueLabel);
  if (!IsListEntry(row)) {
    menu.Get().AddAction(ResetValueLabel);
  }
  return true;
}

void zorynth::UIInspector::OnContextAction(int action) {
  if (m_contextRow < 0 || m_contextRow >= m_shownRowCount) {
    return;
  }
  if (action == CopyValueAction) {
    CopyRowValue(m_contextRow);
  } else if (action == PasteValueAction) {
    PasteRowValue(m_contextRow);
  } else if (action == ResetValueAction) {
    ResetRow(m_contextRow);
  }
}

int zorynth::UIInspector::FindRowOf(const UIElement &element) const {
  const UIElement *current = &element;
  while (current != nullptr) {
    for (int index = 0; index < m_shownRowCount; index++) {
      if (&m_rows[index].Get() == current) {
        return index;
      }
    }
    const Handle<const UIElement> parent = current->GetParent();
    current = parent.IsValid() ? &parent.Get() : nullptr;
  }
  return -1;
}

void zorynth::UIInspector::CopyRowValue(int row) const {
  sf::Clipboard::setString(sf::String::fromUtf8(m_appliedTexts[row].begin(),
                                                m_appliedTexts[row].end()));
}

void zorynth::UIInspector::PasteRowValue(int row) {
  const sf::U8String text = sf::Clipboard::getString().toUtf8();
  m_fields[row].Get().SetString(std::string(text.begin(), text.end()));
}

void zorynth::UIInspector::ResetRow(int row) {
  const int field = m_rowFields[row];
  if (!FindFieldMapping(field).IsValid() || IsListEntry(row)) {
    return;
  }
  m_document->RemoveKey(FindFieldMapping(field), m_inspectedNames[field]);
  OnListChanged();
}

void zorynth::UIInspector::OnListChanged() {
  m_hasChanged = true;
  BuildRows();
  if (m_onChange.IsBound()) {
    m_onChange.Execute();
  }
}

void zorynth::UIInspector::FinishInspecting(int rowCount) {
  m_shownRowCount = rowCount;
  for (int index = m_shownRowCount; index < m_rowCount; index++) {
    m_rows[index].Get().SetVisible(false);
  }
  ScrollTo(0.f);
}

void zorynth::UIInspector::Clear() {
  m_document = nullptr;
  m_mapping = {};
  m_entriesParent = {};
  m_entriesKey.clear();
  m_inheritedCount = 0;
  m_sourceChoiceCount = 0;
  m_inspectedFieldCount = 0;
  m_templateCount = 0;
  m_shownRowCount = 0;
  for (int index = 0; index < m_rowCount; index++) {
    m_rows[index].Get().SetVisible(false);
  }
}

bool zorynth::UIInspector::IsSourceMode(int row) const {
  if (row < 0 || row >= m_shownRowCount) {
    Fatal("UIInspector::IsSourceMode: row out of range");
  }
  return m_isSourceMode[row];
}

void zorynth::UIInspector::SetSourceMode(int row, bool isSourceMode) {
  if (row < 0 || row >= m_shownRowCount) {
    Fatal("UIInspector::SetSourceMode: row out of range");
  }
  if (!m_modeButtons[row].Get().IsVisible()) {
    Fatal("UIInspector::SetSourceMode: field '" + m_fieldNames[row] +
          "' cannot be bound to a source");
  }
  if (IsRowPending(row)) {
    ApplyRow(row);
  }
  m_isSourceMode[row] = isSourceMode;
  RefreshRowText(row);
}

void zorynth::UIInspector::OnButtonPressed(UIButton &button) {
  for (int index = 0; index < m_shownRowCount; index++) {
    if (&m_labelButtons[index].Get() == &button) {
      if (!IsListEntry(index) && IsFoldable(m_rowFields[index])) {
        ToggleFold(index);
      }
      return;
    }
  }
  for (int index = 0; index < m_shownRowCount; index++) {
    if (&m_modeButtons[index].Get() != &button) {
      continue;
    }
    const int field = m_rowFields[index];
    if (IsListEntry(index)) {
      m_document->RemoveItem(FindList(field), m_rowEntries[index]);
      OnListChanged();
    } else if (IsListHeader(index)) {
      ToggleFold(index);
    } else {
      SetSourceMode(index, !m_isSourceMode[index]);
    }
    return;
  }
}

bool zorynth::UIInspector::ConsumeChange() {
  const bool hasChanged = m_hasChanged;
  m_hasChanged = false;
  return hasChanged;
}

void zorynth::UIInspector::OnInitialize(const GameContext &context) {
  UIScrollView::OnInitialize(context);
  m_onChange.Bind(context, *this);
}

void zorynth::UIInspector::OnUpdate(const GameContext &context) {
  UIScrollView::OnUpdate(context);
  for (int index = 0; index < m_shownRowCount; index++) {
    if (IsRowPending(index)) {
      ApplyRow(index);
    }
  }
  SuggestValueChoices();
}

void zorynth::UIInspector::SetValueChoices(int field,
                                           const FieldNameCollector &fields,
                                           int collectedIndex) {
  const int count = fields.GetEnumValueCount(collectedIndex);
  if (count > MaxValueChoices) {
    Fatal("UIInspector::SetValueChoices: too many value choices");
  }
  for (int choice = 0; choice < count; choice++) {
    m_valueChoices[field][choice] = fields.GetEnumValue(collectedIndex, choice);
  }
  m_valueChoiceCounts[field] = count;
}

void zorynth::UIInspector::SuggestValueChoices() {
  for (int index = 0; index < m_shownRowCount; index++) {
    const int field = m_rowFields[index];
    if (IsListEntry(index) && IsStructured(field)) {
      const Handle<UISuggestionList> suggestions =
          UISuggestionList::OpenWhileEditing(*this, m_fields[index]);
      if (suggestions.IsValid()) {
        SuggestPart(field, m_rowEntries[index], suggestions.Get());
      }
      continue;
    }
    const bool hasSourceValue = HasSourceValue(index);
    const bool isReference = m_isInspectedReference[field];
    const bool isCommand = m_isInspectedCommand[field];
    if (IsListHeader(index) ||
        (m_valueChoiceCounts[field] == 0 && !hasSourceValue &&
         !HasKeyChoices(index) && !isReference && !isCommand)) {
      continue;
    }
    const Handle<UISuggestionList> suggestions =
        UISuggestionList::OpenWhileEditing(*this, m_fields[index]);
    if (!suggestions.IsValid()) {
      continue;
    }
    if (isReference) {
      SuggestReferences(suggestions.Get());
      continue;
    }
    if (isCommand) {
      SuggestCommands(suggestions.Get());
      continue;
    }
    if (HasKeyChoices(index)) {
      SuggestKeyChoices(index, suggestions.Get());
      continue;
    }
    if (hasSourceValue) {
      SuggestSources(suggestions.Get());
      continue;
    }
    for (int choice = 0; choice < m_valueChoiceCounts[field]; choice++) {
      suggestions.Get().AddSuggestion(m_valueChoices[field][choice]);
    }
  }
}

bool zorynth::UIInspector::HasSourceValue(int index) const {
  return m_sourceChoiceCount > 0 &&
         (m_isSourceMode[index] || m_entriesParent.IsValid());
}

void zorynth::UIInspector::SuggestFilters(UISuggestionList &suggestions,
                                          std::string_view prefix) const {
  const std::string start =
      prefix.empty() ? std::string()
                     : std::string(prefix) + std::string(FilterSeparator);
  for (int index = 0; index < DataSourceFilter::GetCount(); index++) {
    suggestions.AddSuggestion(
        start + std::string(DataSourceFilter::Get(index).GetName()));
  }
}

bool zorynth::UIInspector::HasKeyChoices(int index) const {
  return m_fieldNames[index] == FilterKey ||
         (m_fieldNames[index] == SourceKey && m_sourceChoiceCount > 0);
}

void zorynth::UIInspector::SuggestKeyChoices(
    int index, UISuggestionList &suggestions) const {
  if (m_fieldNames[index] == FilterKey) {
    SuggestFilters(suggestions, {});
    return;
  }
  SuggestSources(suggestions);
}

void zorynth::UIInspector::SuggestReferences(
    UISuggestionList &suggestions) const {
  suggestions.AddSuggestion(SelfReference);
  for (int index = 0; index < m_referenceChoiceCount; index++) {
    suggestions.AddSuggestion(m_referenceChoices[index]);
  }
}

void zorynth::UIInspector::SuggestCommands(
    UISuggestionList &suggestions) const {
  for (int index = 0; index < UICommand::GetCount(); index++) {
    suggestions.AddSuggestion(UICommand::Get(index).FormatTemplate());
  }
}

void zorynth::UIInspector::SuggestSources(UISuggestionList &suggestions) const {
  for (int index = 0; index < m_sourceChoiceCount; index++) {
    suggestions.AddSuggestion(m_sourceChoices[index]);
  }
}

void zorynth::UIInspector::OnCleanUp(const GameContext &context) {
  m_onChange.Unbind();
  UIScrollView::OnCleanUp(context);
}

void zorynth::UIInspector::AddRow() {
  const Handle<UIElement> row = AddChild<UIElement>();
  row.Get().SetSize({0.f, m_rowHeight});
  const Handle<UIButton> labelButton = row.Get().AddChild<UIButton>();
  labelButton.Get().SetAnchors({0.f, 0.f}, {0.f, 1.f});
  labelButton.Get().SetSize({m_labelWidth, 0.f});
  labelButton.Get().SetNormalColor(sf::Color::Transparent);
  labelButton.Get().Subscribe(HandleOf<ZObject>(*this));
  const Handle<UIText> label = labelButton.Get().AddChild<UIText>();
  label.Get().SetFont(m_font);
  label.Get().SetCharacterSize(m_characterSize);
  label.Get().SetAlignment({0.f, 0.5f});
  const Handle<UITextField> field = row.Get().AddChild<UITextField>();
  field.Get().SetPosition({m_labelWidth, 0.f});
  field.Get().SetSize({-m_labelWidth - ModeButtonWidth, 0.f});
  field.Get().SetFont(m_font);
  field.Get().SetCharacterSize(m_characterSize);
  const Handle<UIButton> modeButton = row.Get().AddChild<UIButton>();
  modeButton.Get().SetAnchors({1.f, 0.f}, {1.f, 1.f});
  modeButton.Get().SetPivot({1.f, 0.f});
  modeButton.Get().SetSize({ModeButtonWidth, 0.f});
  modeButton.Get().Subscribe(HandleOf<ZObject>(*this));
  const Handle<UIText> modeLabel = modeButton.Get().AddChild<UIText>();
  modeLabel.Get().SetFont(m_font);
  modeLabel.Get().SetCharacterSize(m_characterSize);
  modeLabel.Get().SetAlignment({0.5f, 0.5f});
  m_rows[m_rowCount] = row;
  m_labels[m_rowCount] = label;
  m_labelButtons[m_rowCount] = labelButton;
  m_fields[m_rowCount] = field;
  m_modeButtons[m_rowCount] = modeButton;
  m_modeLabels[m_rowCount] = modeLabel;
  const Handle<UIPanel> colorPreview = row.Get().AddChild<UIPanel>();
  colorPreview.Get().SetAnchors({1.f, 0.f}, {1.f, 1.f});
  colorPreview.Get().SetPivot({1.f, 0.f});
  colorPreview.Get().SetPosition({-ColorPreviewMargin, ColorPreviewMargin});
  colorPreview.Get().SetSize(
      {ModeButtonWidth - 2.f * ColorPreviewMargin, -2.f * ColorPreviewMargin});
  colorPreview.Get().SetOutlineColor(sf::Color::White);
  colorPreview.Get().SetOutlineThickness(1.f);
  colorPreview.Get().SetVisible(false);
  m_colorPreviews[m_rowCount] = colorPreview;
  m_rowCount++;
}

void zorynth::UIInspector::ShowRow(int index, const std::string &name,
                                   bool isBindable) {
  m_fieldNames[index] = name;
  m_rows[index].Get().SetVisible(true);
  m_labels[index].Get().SetString(FindIndent(m_rowFields[index]) + name);
  m_fields[index].Get().SetVisible(true);
  m_modeButtons[index].Get().SetVisible(isBindable);
  m_isSourceMode[index] =
      isBindable && !FindSourceName(m_rowFields[index]).empty();
  m_fields[index].Get().CancelEditing();
  RefreshRowText(index);
}

void zorynth::UIInspector::RefreshRowText(int index) {
  m_appliedTexts[index] = FormatRowText(index);
  m_fields[index].Get().SetString(m_appliedTexts[index]);
  m_modeLabels[index].Get().SetString(FindModeLabel(index));
  RefreshColorPreview(index);
}

std::string_view zorynth::UIInspector::FindModeLabel(int row) const {
  if (IsListEntry(row)) {
    return RemoveEntryLabel;
  }
  if (IsListHeader(row)) {
    return m_isCollapsed[m_rowFields[row]] ? CollapsedListLabel
                                           : ExpandedListLabel;
  }
  return m_isSourceMode[row] ? SourceModeLabel : ValueModeLabel;
}

bool zorynth::UIInspector::IsRowPending(int index) const {
  const UITextField &field = m_fields[index].Get();
  return !field.IsEditing() && field.GetString() != m_appliedTexts[index];
}

void zorynth::UIInspector::ApplyRow(int index) {
  UITextField &field = m_fields[index].Get();
  const std::string &name = m_fieldNames[index];
  const std::string text = field.GetString();
  if (!m_mapping.IsValid()) {
    CreateEntriesMapping();
  }
  if (IsListHeader(index)) {
    if (!ResizeList(m_rowFields[index], text)) {
      field.SetString(m_appliedTexts[index]);
      return;
    }
    OnListChanged();
    return;
  }
  if (text.empty() && !IsListEntry(index)) {
    m_document->RemoveKey(FindFieldMapping(m_rowFields[index]), name);
  } else if (!ApplyText(index, text)) {
    field.SetString(m_appliedTexts[index]);
    return;
  }
  RefreshRowText(index);
  if (IsFoldable(m_rowFields[index]) || m_fieldDepths[m_rowFields[index]] > 0) {
    BuildRows();
  }
  m_hasChanged = true;
  if (m_onChange.IsBound()) {
    m_onChange.Execute();
  }
}

void zorynth::UIInspector::CreateEntriesMapping() {
  if (!m_entriesParent.IsValid()) {
    Fatal("UIInspector::CreateEntriesMapping: no mapping to create");
  }
  m_mapping = m_document->AddMapping(m_entriesParent, m_entriesKey);
}

bool zorynth::UIInspector::ApplyText(int index, const std::string &text) {
  if (IsListEntry(index) && IsStructured(m_rowFields[index])) {
    return ApplyPart(m_rowFields[index], m_rowEntries[index], text);
  }
  if (IsListEntry(index) &&
      IsHexEntry(m_rowFields[index], m_rowEntries[index])) {
    return ApplyHexColor(m_rowFields[index], text);
  }
  if (IsListEntry(index) && IsComposite(m_rowFields[index])) {
    return ApplyCompositePart(m_rowFields[index], m_rowEntries[index], text);
  }
  if (IsListEntry(index)) {
    const YamlNode list = FindList(m_rowFields[index]);
    if (!list.IsValid() || m_rowEntries[index] >= list.GetCount()) {
      return false;
    }
    m_document->SetScalar(list.GetItem(m_rowEntries[index]), text);
    return true;
  }
  if (m_isSourceMode[index]) {
    return ApplySource(index, text);
  }
  return m_document->SetValueFromText(FindFieldMapping(m_rowFields[index]),
                                      m_fieldNames[index], text);
}

bool zorynth::UIInspector::ApplyCompositePart(int field, int part,
                                              const std::string &text) {
  if (text.empty()) {
    return false;
  }
  YamlNode list = FindList(field);
  if (!list.IsValid()) {
    const YamlNode mapping = FindFieldMapping(field);
    if (mapping.Find(m_inspectedNames[field]).IsValid()) {
      return false;
    }
    list = m_document->AddSequence(mapping, m_inspectedNames[field]);
  }
  while (list.GetCount() <= part) {
    m_document->AppendScalar(list, m_defaultParts[field][list.GetCount()]);
  }
  m_document->SetScalar(list.GetItem(part), text);
  return true;
}

bool zorynth::UIInspector::IsHexEntry(int field, int entry) const {
  return m_isInspectedColor[field] && entry == m_partCounts[field];
}

std::string zorynth::UIInspector::FindCompositePart(int field, int part) const {
  const YamlNode list = FindList(field);
  if (list.IsValid() && part < list.GetCount()) {
    return std::string(list.GetItem(part).GetScalar());
  }
  return m_defaultParts[field][part];
}

bool zorynth::UIInspector::FindColorComponents(int field,
                                               int *components) const {
  if (!m_isInspectedColor[field] ||
      m_partCounts[field] != ColorComponentCount) {
    return false;
  }
  for (int part = 0; part < ColorComponentCount; part++) {
    const std::string text = FindCompositePart(field, part);
    const char *end = text.data() + text.size();
    const std::from_chars_result result =
        std::from_chars(text.data(), end, components[part]);
    if (result.ec != std::errc() || result.ptr != end || components[part] < 0 ||
        components[part] > OpaqueAlpha) {
      return false;
    }
  }
  return true;
}

std::string zorynth::UIInspector::FormatHexColor(int field) const {
  int components[ColorComponentCount]{};
  if (!FindColorComponents(field, components)) {
    return {};
  }
  std::string hex(1, HexPrefix);
  for (int part = 0; part < ColorComponentCount; part++) {
    hex += FormatHexComponent(components[part]);
  }
  return hex;
}

void zorynth::UIInspector::RefreshColorPreview(int row) {
  UIPanel &preview = m_colorPreviews[row].Get();
  int components[ColorComponentCount]{};
  const bool isShown =
      !IsListEntry(row) && FindColorComponents(m_rowFields[row], components);
  preview.SetVisible(isShown);
  if (isShown) {
    preview.SetBackgroundColor({static_cast<std::uint8_t>(components[0]),
                                static_cast<std::uint8_t>(components[1]),
                                static_cast<std::uint8_t>(components[2]),
                                static_cast<std::uint8_t>(components[3])});
  }
}

bool zorynth::UIInspector::ApplyHexColor(int field, std::string_view text) {
  int components[ColorComponentCount]{};
  if (m_partCounts[field] != ColorComponentCount ||
      !ParseHexComponents(text, components)) {
    return false;
  }
  for (int part = 0; part < ColorComponentCount; part++) {
    ApplyCompositePart(field, part, std::to_string(components[part]));
  }
  return true;
}

bool zorynth::UIInspector::ApplySource(int index, const std::string &text) {
  const std::size_t separator = text.find(FilterSeparatorCharacter);
  const std::string sourceName(
      TrimSpaces(std::string_view(text).substr(0, separator)));
  const std::string filterName(
      separator == std::string::npos
          ? std::string_view()
          : TrimSpaces(std::string_view(text).substr(separator + 1)));
  if (!DataSourceDeclaration::IsValidName(sourceName)) {
    return false;
  }
  if (!filterName.empty() && DataSourceFilter::Find(filterName) == nullptr) {
    return false;
  }
  const std::string &name = m_fieldNames[index];
  const int field = m_rowFields[index];
  const YamlNode mapping = FindFieldMapping(field);
  if (FindSourceName(field).empty()) {
    std::string binding = "{" + std::string(SourceKey) + ": " + sourceName;
    if (!filterName.empty()) {
      binding += ", " + std::string(FilterKey) + ": " + filterName;
    }
    return m_document->SetValueFromText(mapping, name, binding + "}");
  }
  const YamlNode value = mapping.Find(name);
  m_document->SetScalarValue(value, SourceKey, sourceName);
  if (filterName.empty()) {
    m_document->RemoveKey(value, FilterKey);
  } else {
    m_document->SetScalarValue(value, FilterKey, filterName);
  }
  return true;
}

std::string zorynth::UIInspector::FormatRowText(int index) const {
  if (IsListEntry(index) && IsStructured(m_rowFields[index])) {
    return FormatPart(m_rowFields[index], m_rowEntries[index]);
  }
  if (IsListEntry(index) &&
      IsHexEntry(m_rowFields[index], m_rowEntries[index])) {
    return FormatHexColor(m_rowFields[index]);
  }
  if (IsListEntry(index)) {
    const YamlNode list = FindList(m_rowFields[index]);
    return list.IsValid() && m_rowEntries[index] < list.GetCount()
               ? m_document->FormatInline(list.GetItem(m_rowEntries[index]))
               : std::string();
  }
  if (IsListHeader(index)) {
    return std::to_string(CountListEntries(m_rowFields[index]));
  }
  return m_isSourceMode[index] ? FormatSource(m_rowFields[index])
                               : FormatValue(m_rowFields[index]);
}

std::string zorynth::UIInspector::FindSourceName(int field) const {
  return FindBindingValue(field, SourceKey);
}

std::string zorynth::UIInspector::FindBindingValue(int field,
                                                   std::string_view key) const {
  const YamlNode mapping = FindFieldMapping(field);
  if (!mapping.IsValid()) {
    return {};
  }
  const YamlNode value = mapping.Find(m_inspectedNames[field]);
  if (!value.IsValid() || !value.IsMapping()) {
    return {};
  }
  const YamlNode binding = value.Find(key);
  if (!binding.IsValid() || !binding.IsScalar()) {
    return {};
  }
  return std::string(binding.GetScalar());
}

std::string zorynth::UIInspector::FormatSource(int field) const {
  const std::string filterName = FindBindingValue(field, FilterKey);
  if (filterName.empty()) {
    return FindSourceName(field);
  }
  return FindSourceName(field) + std::string(FilterSeparator) + filterName;
}

std::string zorynth::UIInspector::FormatValue(int field) const {
  const YamlNode mapping = FindFieldMapping(field);
  const YamlNode value =
      mapping.IsValid() ? mapping.Find(m_inspectedNames[field]) : YamlNode{};
  if (value.IsValid()) {
    return m_document->FormatInline(value);
  }
  const YamlNode inherited = FindInheritedValue(field);
  return inherited.IsValid() ? inherited.GetDocument().FormatInline(inherited)
                             : std::string();
}

zorynth::YamlNode zorynth::UIInspector::FindInheritedValue(int field) const {
  if (m_fieldDepths[field] > 0) {
    return {};
  }
  for (int index = 0; index < m_inheritedCount; index++) {
    const YamlNode value =
        m_inheritedMappings[index].Find(m_inspectedNames[field]);
    if (value.IsValid()) {
      return value;
    }
  }
  return {};
}

zorynth::UIInspector::Structure
zorynth::UIInspector::FindStructure(int field) const {
  const YamlNode value = FindStructureValue(field);
  if (!value.IsValid()) {
    return Structure::None;
  }
  if (m_isInspectedCommand[field] && value.Find(CommandKey).IsValid()) {
    return Structure::Command;
  }
  if (m_isInspectedBindable[field] && value.Find(SourceKey).IsValid()) {
    return Structure::Binding;
  }
  if (value.Find(FilterKey).IsValid() && !value.Find(SourceKey).IsValid()) {
    return Structure::FilteredSource;
  }
  return Structure::None;
}

zorynth::YamlNode zorynth::UIInspector::FindStructureValue(int field) const {
  const YamlNode mapping = FindFieldMapping(field);
  if (!mapping.IsValid()) {
    return {};
  }
  const YamlNode value = mapping.Find(m_inspectedNames[field]);
  return value.IsValid() && value.IsMapping() ? value : YamlNode{};
}

int zorynth::UIInspector::CountStructureParts(int field) const {
  switch (FindStructure(field)) {
  case Structure::Binding:
    return BindingPartCount;
  case Structure::Command: {
    const YamlNode value = FindStructureValue(field);
    const UICommand *command = FindCommand(value);
    const YamlNode params = FindParams(value);
    if (command != nullptr) {
      return 1 + command->GetParamCount();
    }
    return 1 + (params.IsValid() ? params.GetCount() : 0);
  }
  case Structure::FilteredSource: {
    const YamlNode value = FindStructureValue(field);
    const DataSourceFilter *filter = FindFilter(value);
    const YamlNode params = FindParams(value);
    if (filter != nullptr) {
      return 1 + filter->GetParamCount();
    }
    return 1 + (params.IsValid() ? params.GetCount() : 0);
  }
  case Structure::None:
    break;
  }
  return 0;
}

std::string zorynth::UIInspector::FormatPartLabel(int field, int part) const {
  switch (FindStructure(field)) {
  case Structure::Binding:
    return std::string(part == SourcePart ? SourceKey : FilterKey);
  case Structure::Command:
    return part == 0 ? std::string(CommandKey)
                     : std::string(ParamLabelPrefix) + std::to_string(part);
  case Structure::FilteredSource:
    return part == 0 ? std::string(FilterKey)
                     : std::string(ParamLabelPrefix) + std::to_string(part);
  case Structure::None:
    break;
  }
  return {};
}

zorynth::YamlNode zorynth::UIInspector::FindPartNode(int field,
                                                     int part) const {
  const YamlNode value = FindStructureValue(field);
  switch (FindStructure(field)) {
  case Structure::Binding:
    return value.Find(part == SourcePart ? SourceKey : FilterKey);
  case Structure::Command:
  case Structure::FilteredSource: {
    if (part == 0) {
      return value.Find(FindStructure(field) == Structure::Command ? CommandKey
                                                                   : FilterKey);
    }
    const YamlNode params = FindParams(value);
    return params.IsValid() && part - 1 < params.GetCount()
               ? params.GetItem(part - 1)
               : YamlNode{};
  }
  case Structure::None:
    break;
  }
  return {};
}

std::string zorynth::UIInspector::FormatPart(int field, int part) const {
  const YamlNode node = FindPartNode(field, part);
  if (!node.IsValid()) {
    return {};
  }
  return node.IsScalar() ? std::string(node.GetScalar())
                         : m_document->FormatInline(node);
}

bool zorynth::UIInspector::ApplyPart(int field, int part,
                                     const std::string &text) {
  const YamlNode value = FindStructureValue(field);
  const std::string_view trimmed = TrimSpaces(text);
  switch (FindStructure(field)) {
  case Structure::Binding:
    return ApplyBindingPart(value, part, trimmed);
  case Structure::Command:
    return ApplyCommandPart(value, part, trimmed);
  case Structure::FilteredSource:
    return ApplyFilteredSourcePart(value, part, trimmed);
  case Structure::None:
    break;
  }
  return false;
}

bool zorynth::UIInspector::ApplyBindingPart(YamlNode value, int part,
                                            std::string_view text) {
  if (part == SourcePart) {
    if (!DataSourceDeclaration::IsValidName(text)) {
      return false;
    }
    m_document->SetScalarValue(value, SourceKey, text);
    return true;
  }
  if (text.empty()) {
    m_document->RemoveKey(value, FilterKey);
    return true;
  }
  if (DataSourceFilter::Find(text) == nullptr) {
    return false;
  }
  m_document->SetScalarValue(value, FilterKey, text);
  return true;
}

void zorynth::UIInspector::SuggestPart(int field, int part,
                                       UISuggestionList &suggestions) const {
  const Structure structure = FindStructure(field);
  if (structure == Structure::Command) {
    SuggestCommandPart(FindStructureValue(field), part, suggestions);
    return;
  }
  if (structure == Structure::FilteredSource) {
    if (part == 0) {
      SuggestFilters(suggestions, {});
    } else {
      SuggestSources(suggestions);
    }
    return;
  }
  if (structure != Structure::Binding) {
    return;
  }
  if (part == SourcePart) {
    SuggestSources(suggestions);
    return;
  }
  SuggestFilters(suggestions, {});
}

bool zorynth::UIInspector::ApplyCommandPart(YamlNode value, int part,
                                            std::string_view text) {
  if (part == 0) {
    const UICommand *command = UICommand::Find(text);
    if (command == nullptr) {
      return false;
    }
    if (FindCommand(value) != command && value.Find(ParamsKey).IsValid()) {
      m_document->RemoveKey(value, ParamsKey);
    }
    m_document->SetScalarValue(value, CommandKey, text);
    ResizeCommandParams(value, *command);
    return true;
  }
  YamlNode params = FindParams(value);
  if (!params.IsValid()) {
    if (value.Find(ParamsKey).IsValid()) {
      return false;
    }
    params = m_document->AddSequence(value, ParamsKey);
  }
  while (params.GetCount() < part) {
    m_document->AppendScalar(params, "");
  }
  return m_document->SetItemFromText(params, part - 1, text);
}

void zorynth::UIInspector::ResizeCommandParams(YamlNode value,
                                               const UICommand &command) {
  const int count = command.GetParamCount();
  if (value.Find(ParamsKey).IsValid() && !FindParams(value).IsValid()) {
    m_document->RemoveKey(value, ParamsKey);
  }
  if (count == 0) {
    if (value.Find(ParamsKey).IsValid()) {
      m_document->RemoveKey(value, ParamsKey);
    }
    return;
  }
  YamlNode params = FindParams(value);
  if (!params.IsValid()) {
    params = m_document->AddSequence(value, ParamsKey);
  }
  while (params.GetCount() > count) {
    m_document->RemoveItem(params, params.GetCount() - 1);
  }
  while (params.GetCount() < count) {
    const int index = params.GetCount();
    m_document->AppendScalar(params, "");
    m_document->SetItemFromText(params, index,
                                command.FormatParamTemplate(index));
  }
}

const zorynth::UICommand *zorynth::UIInspector::FindCommand(YamlNode value) {
  const YamlNode name = value.Find(CommandKey);
  return name.IsValid() && name.IsScalar() ? UICommand::Find(name.GetScalar())
                                           : nullptr;
}

const zorynth::DataSourceFilter *
zorynth::UIInspector::FindFilter(YamlNode value) {
  const YamlNode name = value.Find(FilterKey);
  return name.IsValid() && name.IsScalar()
             ? DataSourceFilter::Find(name.GetScalar())
             : nullptr;
}

zorynth::YamlNode zorynth::UIInspector::FindParams(YamlNode value) {
  const YamlNode params = value.Find(ParamsKey);
  return params.IsValid() && params.IsSequence() ? params : YamlNode{};
}

void zorynth::UIInspector::SuggestCommandPart(
    YamlNode value, int part, UISuggestionList &suggestions) const {
  if (part == 0) {
    for (int index = 0; index < UICommand::GetCount(); index++) {
      suggestions.AddSuggestion(UICommand::Get(index).GetName());
    }
    return;
  }
  const UICommand *command = FindCommand(value);
  if (command == nullptr || part > command->GetParamCount()) {
    return;
  }
  suggestions.AddSuggestion(command->FormatParamTemplate(part - 1));
  const UICommandParamKind kind = command->GetParam(part - 1).Kind;
  if (kind != UICommandParamKind::Read && kind != UICommandParamKind::Write) {
    return;
  }
  for (int index = 0; index < m_sourceChoiceCount; index++) {
    suggestions.AddSuggestion("{" + std::string(SourceKey) + ": " +
                              m_sourceChoices[index] + "}");
  }
}

bool zorynth::UIInspector::ApplyFilteredSourcePart(YamlNode value, int part,
                                                   std::string_view text) {
  if (part == 0) {
    const DataSourceFilter *filter = DataSourceFilter::Find(text);
    if (filter == nullptr) {
      return false;
    }
    if (FindFilter(value) != filter && value.Find(ParamsKey).IsValid()) {
      m_document->RemoveKey(value, ParamsKey);
    }
    m_document->SetScalarValue(value, FilterKey, text);
    ResizeFilterParams(value, *filter);
    return true;
  }
  if (!DataSourceDeclaration::IsValidName(text)) {
    return false;
  }
  YamlNode params = FindParams(value);
  if (!params.IsValid()) {
    if (value.Find(ParamsKey).IsValid()) {
      return false;
    }
    params = m_document->AddSequence(value, ParamsKey);
  }
  while (params.GetCount() < part) {
    m_document->AppendScalar(params, SourcePlaceholder);
  }
  return m_document->SetItemFromText(params, part - 1, text);
}

void zorynth::UIInspector::ResizeFilterParams(YamlNode value,
                                              const DataSourceFilter &filter) {
  if (value.Find(ParamsKey).IsValid() && !FindParams(value).IsValid()) {
    m_document->RemoveKey(value, ParamsKey);
  }
  YamlNode params = FindParams(value);
  if (!params.IsValid()) {
    params = m_document->AddSequence(value, ParamsKey);
  }
  while (params.GetCount() > filter.GetParamCount()) {
    m_document->RemoveItem(params, params.GetCount() - 1);
  }
  while (params.GetCount() < filter.GetParamCount()) {
    m_document->AppendScalar(params, SourcePlaceholder);
  }
}
