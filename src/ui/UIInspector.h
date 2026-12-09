#ifndef __UI_INSPECTOR
#define __UI_INSPECTOR

#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/IUIContextMenuListener.h"
#include "ui/UICommandList.h"
#include "ui/UIScrollView.h"
#include "yaml/YamlNode.h"
#include <string>
#include <string_view>

namespace zorynth {
class FieldNameCollector;
class UISourceList;
class UISuggestionList;
class UICommand;
class DataSourceFilter;
class UIButton;
class UIPanel;
class UIText;
class UITextField;
class YamlDocument;

class UIInspector : public UIScrollView,
                    public IUIButtonListener,
                    public IUIContextMenuListener {
public:
  static constexpr int MaxRows = static_cast<int>(MaxChildren);
  static constexpr int MaxValueChoices = 32;
  static constexpr int MaxParts = 4;
  static constexpr int MaxSourceChoices = 256;
  static constexpr int MaxReferenceChoices = 256;
  static constexpr int MaxInheritedMappings = 8;
  static constexpr std::string_view SelfReference = "self";
  static constexpr unsigned DefaultCharacterSize = 16;
  static constexpr float DefaultRowHeight = 28.f;
  static constexpr float DefaultLabelWidth = 140.f;
  static constexpr float ModeButtonWidth = 40.f;
  static constexpr float ColorPreviewMargin = 4.f;
  static constexpr std::string_view SourceKey = "source";
  static constexpr std::string_view FilterKey = "filter";
  static constexpr std::string_view CommandKey = "command";
  static constexpr std::string_view ParamsKey = "params";
  static constexpr std::string_view ParamLabelPrefix = "param_";
  static constexpr std::string_view SourcePlaceholder = "<source>";
  static constexpr std::string_view FilterSeparator = " | ";
  static constexpr std::string_view SourceModeLabel = "src";
  static constexpr std::string_view ValueModeLabel = "val";
  static constexpr std::string_view ExpandedListLabel = "v";
  static constexpr std::string_view CollapsedListLabel = ">";
  static constexpr std::string_view ExpandedPrefix = "v ";
  static constexpr std::string_view CollapsedPrefix = "> ";
  static constexpr std::string_view EntryIndent = "    ";
  static constexpr std::string_view RemoveEntryLabel = "x";
  static constexpr std::string_view DefaultListEntry = "0";
  static constexpr std::string_view DefaultObjectEntry = "{}";
  static constexpr std::string_view HexPartLabel = "hex";
  static constexpr int NoEntry = -1;
  static constexpr std::string_view CopyValueLabel = "Copier la valeur";
  static constexpr std::string_view PasteValueLabel = "Coller la valeur";
  static constexpr std::string_view ResetValueLabel = "Réinitialiser";

  void Describe(FieldVisitor &visitor) override;

  void Inspect(YamlDocument &document, YamlNode mapping,
               const FieldNameCollector &fields);
  void InspectOverride(YamlDocument &document, YamlNode parent,
                       std::string_view key, const FieldNameCollector &fields,
                       const YamlNode *inherited, int inheritedCount);
  void InspectKeys(YamlDocument &document, YamlNode mapping);
  void SetSourceChoices(const UISourceList &sources);
  void SetReferenceChoices(const std::string *entityIds, int count);
  void InspectEntries(YamlDocument &document, YamlNode parent,
                      std::string_view key, const UISourceList &names);
  void Clear();
  bool ConsumeChange();
  bool IsSourceMode(int row) const;
  void SetSourceMode(int row, bool isSourceMode);

  void OnButtonPressed(UIButton &button) override;
  void OnContextAction(int action) override;

  void SetFont(const AssetHandle<FontAsset> &font) { m_font = font; }
  const AssetHandle<FontAsset> &GetFont() const { return m_font; }

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;
  void OnCleanUp(const GameContext &context) override;
  bool OnContextClick(UIElement &target, sf::Vector2f point) override;

private:
  enum class Structure { None, Binding, Command, FilteredSource };

  void StartInspecting(YamlDocument &document, YamlNode mapping);
  void AddCollectedFields(const FieldNameCollector &fields);
  YamlNode FindInheritedValue(int field) const;
  void AddInspectedField(const std::string &name, bool isBindable);
  int InstantiateField(int fieldTemplate, YamlNode mapping);
  void CopyField(int from, int to);
  std::string FindIndent(int field) const;
  bool IsShownForType(int field, YamlNode object) const;
  void SetListCapacity(int field, int capacity);
  void SetParts(int field, const std::string_view *names, int count);
  bool ApplyCompositePart(int field, int part, const std::string &text);
  bool IsHexEntry(int field, int entry) const;
  std::string FindCompositePart(int field, int part) const;
  bool FindColorComponents(int field, int *components) const;
  std::string FormatHexColor(int field) const;
  void RefreshColorPreview(int row);
  bool ApplyHexColor(int field, std::string_view text);
  bool IsFoldable(int field) const;
  bool IsComposite(int field) const { return m_partCounts[field] > 0; }
  Structure FindStructure(int field) const;
  bool IsStructured(int field) const {
    return FindStructure(field) != Structure::None;
  }
  YamlNode FindStructureValue(int field) const;
  int CountStructureParts(int field) const;
  std::string FormatPartLabel(int field, int part) const;
  YamlNode FindPartNode(int field, int part) const;
  std::string FormatPart(int field, int part) const;
  bool ApplyPart(int field, int part, const std::string &text);
  bool ApplyBindingPart(YamlNode value, int part, std::string_view text);
  bool ApplyCommandPart(YamlNode value, int part, std::string_view text);
  void ResizeCommandParams(YamlNode value, const UICommand &command);
  bool ApplyFilteredSourcePart(YamlNode value, int part, std::string_view text);
  void ResizeFilterParams(YamlNode value, const DataSourceFilter &filter);
  static const UICommand *FindCommand(YamlNode value);
  static const DataSourceFilter *FindFilter(YamlNode value);
  static YamlNode FindParams(YamlNode value);
  void SuggestPart(int field, int part, UISuggestionList &suggestions) const;
  void SuggestCommandPart(YamlNode value, int part,
                          UISuggestionList &suggestions) const;
  int CountShownEntries(int field) const;
  void ShowFoldMarker(int row);
  void ToggleFold(int row);
  void BuildRows();
  int ShowFieldRows(int field, int row, int lastRow);
  int ShowObjectEntries(int field, int row, int lastRow);
  int ShowItemFields(int field, YamlNode item, int row, int lastRow);
  int ShowListEntries(int field, int firstRow, int maxRows);
  std::string_view FindModeLabel(int row) const;
  void ShowListEntry(int row, int field, int entry);
  bool IsListHeader(int row) const;
  bool IsListEntry(int row) const { return m_rowEntries[row] != NoEntry; }
  YamlNode FindList(int field) const;
  int CountListEntries(int field) const;
  bool ResizeList(int field, const std::string &text);
  bool AppendListEntry(int field, YamlNode list);
  std::string FindDefaultEntry(int field) const;
  void OnListChanged();
  int FindRowOf(const UIElement &element) const;
  void CopyRowValue(int row) const;
  void PasteRowValue(int row);
  void ResetRow(int row);
  void FinishInspecting(int rowCount);
  void CreateEntriesMapping();
  void AddRow();
  void ShowRow(int index, const std::string &name, bool isBindable);
  void ApplyRow(int index);
  bool ApplyText(int index, const std::string &text);
  bool ApplySource(int index, const std::string &text);
  void RefreshRowText(int index);
  void SetValueChoices(int field, const FieldNameCollector &fields,
                       int collectedIndex);
  void SuggestValueChoices();
  bool HasSourceValue(int index) const;
  void SuggestSources(UISuggestionList &suggestions) const;
  void SuggestFilters(UISuggestionList &suggestions,
                      std::string_view prefix) const;
  void SuggestKeyChoices(int index, UISuggestionList &suggestions) const;
  bool HasKeyChoices(int index) const;
  void SuggestReferences(UISuggestionList &suggestions) const;
  void SuggestCommands(UISuggestionList &suggestions) const;
  bool IsRowPending(int index) const;
  std::string FormatRowText(int index) const;
  std::string FormatValue(int field) const;
  std::string FindSourceName(int field) const;
  std::string FindBindingValue(int field, std::string_view key) const;
  std::string FormatSource(int field) const;
  YamlNode FindFieldMapping(int field) const;

  AssetHandle<FontAsset> m_font;
  unsigned m_characterSize = DefaultCharacterSize;
  float m_rowHeight = DefaultRowHeight;
  float m_labelWidth = DefaultLabelWidth;
  UICommandList m_onChange;
  YamlDocument *m_document = nullptr;
  YamlNode m_mapping;
  YamlNode m_lastInspectedMapping;
  bool m_isReinspecting = false;
  YamlNode m_entriesParent;
  std::string m_entriesKey;
  YamlNode m_inheritedMappings[MaxInheritedMappings]{};
  int m_inheritedCount = 0;
  Handle<UIElement> m_rows[MaxRows]{};
  Handle<UIText> m_labels[MaxRows]{};
  Handle<UITextField> m_fields[MaxRows]{};
  Handle<UIButton> m_modeButtons[MaxRows]{};
  Handle<UIText> m_modeLabels[MaxRows]{};
  Handle<UIPanel> m_colorPreviews[MaxRows]{};
  bool m_isSourceMode[MaxRows]{};
  std::string m_fieldNames[MaxRows];
  std::string m_appliedTexts[MaxRows];
  std::string m_inspectedNames[MaxRows];
  bool m_isInspectedBindable[MaxRows]{};
  bool m_isInspectedReference[MaxRows]{};
  bool m_isInspectedCommand[MaxRows]{};
  bool m_isInspectedColor[MaxRows]{};
  std::string_view m_valueChoices[MaxRows][MaxValueChoices]{};
  int m_valueChoiceCounts[MaxRows]{};
  int m_inspectedFieldCount = 0;
  int m_templateCount = 0;
  int m_fieldDepths[MaxRows]{};
  bool m_isInspectedObjectList[MaxRows]{};
  bool m_isInspectedObject[MaxRows]{};
  std::string_view m_objectTypes[MaxRows]{};
  int m_fieldTemplates[MaxRows]{};
  YamlNode m_fieldMappings[MaxRows];
  int m_rowFields[MaxRows]{};
  int m_rowEntries[MaxRows]{};
  int m_listCapacities[MaxRows]{};
  bool m_isCollapsed[MaxRows]{};
  bool m_hasKeptFold[MaxRows]{};
  const std::string_view *m_partNames[MaxRows]{};
  int m_partCounts[MaxRows]{};
  std::string m_defaultParts[MaxRows][MaxParts];
  Handle<UIButton> m_labelButtons[MaxRows]{};
  std::string m_sourceChoices[MaxSourceChoices];
  int m_sourceChoiceCount = 0;
  std::string m_referenceChoices[MaxReferenceChoices];
  int m_referenceChoiceCount = 0;
  int m_rowCount = 0;
  int m_shownRowCount = 0;
  bool m_hasChanged = false;
  int m_contextRow = -1;
};
} // namespace zorynth

#endif // __UI_INSPECTOR
