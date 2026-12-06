#include "ui/UIInspector.h"
#include "core/Fatal.h"
#include "core/FieldNameCollector.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "ui/UIElementType.h"
#include "ui/UIText.h"
#include "ui/UITextField.h"
#include "yaml/YamlDocument.h"

namespace {
REGISTER_UI_ELEMENT(UIInspector);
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
  if (!mapping.IsValid() || !mapping.IsMapping() ||
      &mapping.GetDocument() != &document) {
    Fatal("UIInspector::Inspect: expected a mapping of the document");
  }
  if (fields.GetCount() > MaxRows) {
    Fatal("UIInspector::Inspect: too many fields");
  }
  if (!m_font.IsValid()) {
    Fatal("UIInspector::Inspect: font is not set");
  }
  m_document = &document;
  m_mapping = mapping;
  while (m_rowCount < fields.GetCount()) {
    AddRow();
  }
  for (int index = 0; index < fields.GetCount(); index++) {
    ShowRow(index, fields.GetName(index));
  }
  m_shownRowCount = fields.GetCount();
  for (int index = m_shownRowCount; index < m_rowCount; index++) {
    m_rows[index].Get().SetVisible(false);
  }
  ScrollTo(0.f);
}

void zorynth::UIInspector::Clear() {
  m_document = nullptr;
  m_mapping = {};
  m_shownRowCount = 0;
  for (int index = 0; index < m_rowCount; index++) {
    m_rows[index].Get().SetVisible(false);
  }
}

bool zorynth::UIInspector::ConsumeChange() {
  const bool hasChanged = m_hasChanged;
  m_hasChanged = false;
  return hasChanged;
}

void zorynth::UIInspector::OnInitialize(const GameContext &context) {
  UIScrollView::OnInitialize(context);
  m_onChange.Bind(context.DataSources, *this);
}

void zorynth::UIInspector::OnUpdate(const GameContext &context) {
  UIScrollView::OnUpdate(context);
  for (int index = 0; index < m_shownRowCount; index++) {
    const UITextField &field = m_fields[index].Get();
    if (!field.IsEditing() && field.GetString() != m_appliedTexts[index]) {
      ApplyRow(index);
    }
  }
}

void zorynth::UIInspector::OnCleanUp(const GameContext &context) {
  m_onChange.Unbind();
  UIScrollView::OnCleanUp(context);
}

void zorynth::UIInspector::AddRow() {
  const Handle<UIElement> row = AddChild<UIElement>();
  row.Get().SetSize({0.f, m_rowHeight});
  const Handle<UIText> label = row.Get().AddChild<UIText>();
  label.Get().SetAnchors({0.f, 0.f}, {0.f, 1.f});
  label.Get().SetSize({m_labelWidth, 0.f});
  label.Get().SetFont(m_font);
  label.Get().SetCharacterSize(m_characterSize);
  label.Get().SetAlignment({0.f, 0.5f});
  const Handle<UITextField> field = row.Get().AddChild<UITextField>();
  field.Get().SetPosition({m_labelWidth, 0.f});
  field.Get().SetSize({-m_labelWidth, 0.f});
  field.Get().SetFont(m_font);
  field.Get().SetCharacterSize(m_characterSize);
  m_rows[m_rowCount] = row;
  m_labels[m_rowCount] = label;
  m_fields[m_rowCount] = field;
  m_rowCount++;
}

void zorynth::UIInspector::ShowRow(int index, const std::string &name) {
  m_fieldNames[index] = name;
  m_appliedTexts[index] = FormatValue(name);
  m_rows[index].Get().SetVisible(true);
  m_labels[index].Get().SetString(name);
  UITextField &field = m_fields[index].Get();
  field.CancelEditing();
  field.SetString(m_appliedTexts[index]);
}

void zorynth::UIInspector::ApplyRow(int index) {
  UITextField &field = m_fields[index].Get();
  const std::string &name = m_fieldNames[index];
  if (field.GetString().empty()) {
    m_document->RemoveKey(m_mapping, name);
  } else if (!m_document->SetValueFromText(m_mapping, name,
                                           field.GetString())) {
    field.SetString(m_appliedTexts[index]);
    return;
  }
  m_appliedTexts[index] = FormatValue(name);
  field.SetString(m_appliedTexts[index]);
  m_hasChanged = true;
  if (m_onChange.IsBound()) {
    m_onChange.Execute();
  }
}

std::string zorynth::UIInspector::FormatValue(const std::string &name) const {
  const YamlNode value = m_mapping.Find(name);
  return value.IsValid() ? m_document->FormatInline(value) : std::string();
}
