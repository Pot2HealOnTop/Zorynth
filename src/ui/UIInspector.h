#ifndef __UI_INSPECTOR
#define __UI_INSPECTOR

#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "core/Handle.h"
#include "ui/UICommandList.h"
#include "ui/UIScrollView.h"
#include "yaml/YamlNode.h"
#include <string>

namespace zorynth {
class FieldNameCollector;
class UIText;
class UITextField;
class YamlDocument;

class UIInspector : public UIScrollView {
public:
  static constexpr int MaxRows = static_cast<int>(MaxChildren);
  static constexpr unsigned DefaultCharacterSize = 16;
  static constexpr float DefaultRowHeight = 28.f;
  static constexpr float DefaultLabelWidth = 140.f;

  void Describe(FieldVisitor &visitor) override;

  void Inspect(YamlDocument &document, YamlNode mapping,
               const FieldNameCollector &fields);
  void Clear();
  bool ConsumeChange();

  void SetFont(const AssetHandle<FontAsset> &font) { m_font = font; }
  const AssetHandle<FontAsset> &GetFont() const { return m_font; }

protected:
  void OnInitialize(const GameContext &context) override;
  void OnUpdate(const GameContext &context) override;
  void OnCleanUp(const GameContext &context) override;

private:
  void AddRow();
  void ShowRow(int index, const std::string &name);
  void ApplyRow(int index);
  std::string FormatValue(const std::string &name) const;

  AssetHandle<FontAsset> m_font;
  unsigned m_characterSize = DefaultCharacterSize;
  float m_rowHeight = DefaultRowHeight;
  float m_labelWidth = DefaultLabelWidth;
  UICommandList m_onChange;
  YamlDocument *m_document = nullptr;
  YamlNode m_mapping;
  Handle<UIElement> m_rows[MaxRows]{};
  Handle<UIText> m_labels[MaxRows]{};
  Handle<UITextField> m_fields[MaxRows]{};
  std::string m_fieldNames[MaxRows];
  std::string m_appliedTexts[MaxRows];
  int m_rowCount = 0;
  int m_shownRowCount = 0;
  bool m_hasChanged = false;
};
} // namespace zorynth

#endif // __UI_INSPECTOR
