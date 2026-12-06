#include "ui/UITreeView.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "ui/UIElementType.h"
#include "ui/UITreeNode.h"

namespace {
REGISTER_UI_ELEMENT(UITreeView);
} // namespace

void zorynth::UITreeView::Describe(FieldVisitor &visitor) {
  UIScrollView::Describe(visitor);
  visitor.Field("font", m_font);
  int characterSize = static_cast<int>(m_characterSize);
  visitor.Field("character_size", characterSize);
  if (characterSize <= 0) {
    Fatal("UITreeView::Describe: character size must be positive");
  }
  SetCharacterSize(static_cast<unsigned>(characterSize));
  float rowHeight = m_rowHeight;
  visitor.Field("row_height", rowHeight);
  SetRowHeight(rowHeight);
  float indent = m_indent;
  visitor.Field("indent", indent);
  SetIndent(indent);
  visitor.Field("selected_color", m_selectedColor);
  visitor.Field("on_select", m_onSelect);
}

zorynth::Handle<zorynth::UITreeNode>
zorynth::UITreeView::AddNode(std::string_view label) {
  return CreateNode(*this, label);
}

void zorynth::UITreeView::Clear() {
  m_selected.Reset();
  for (std::size_t index = 0; index < GetChildCount(); index++) {
    RemoveChild(GetChild(index));
  }
}

void zorynth::UITreeView::Select(Handle<UITreeNode> node) {
  if (m_selected.IsValid()) {
    m_selected.Get().SetSelected(false);
  }
  m_selected = node;
  if (m_selected.IsValid()) {
    m_selected.Get().SetSelected(true);
  }
  if (m_onSelect.IsBound()) {
    m_onSelect.Execute();
  }
}

void zorynth::UITreeView::SetCharacterSize(unsigned characterSize) {
  if (characterSize == 0) {
    Fatal("UITreeView::SetCharacterSize: character size must be positive");
  }
  m_characterSize = characterSize;
}

void zorynth::UITreeView::SetRowHeight(float rowHeight) {
  if (rowHeight <= 0.f) {
    Fatal("UITreeView::SetRowHeight: row height must be positive");
  }
  m_rowHeight = rowHeight;
}

void zorynth::UITreeView::SetIndent(float indent) {
  if (indent < 0.f) {
    Fatal("UITreeView::SetIndent: indent must not be negative");
  }
  m_indent = indent;
}

void zorynth::UITreeView::OnInitialize(const GameContext &context) {
  UIScrollView::OnInitialize(context);
  m_onSelect.Bind(context.DataSources, *this);
}

void zorynth::UITreeView::OnCleanUp(const GameContext &context) {
  m_onSelect.Unbind();
  UIScrollView::OnCleanUp(context);
}

void zorynth::UITreeView::LayoutChildren() {
  for (std::size_t index = 0; index < GetChildCount(); index++) {
    UITreeNode *node = dynamic_cast<UITreeNode *>(&GetChild(index).Get());
    if (node != nullptr && node->IsVisible()) {
      node->RefreshHeight();
    }
  }
  UIScrollView::LayoutChildren();
}

zorynth::Handle<zorynth::UITreeNode>
zorynth::UITreeView::CreateNode(UIElement &parent, std::string_view label) {
  if (!m_font.IsValid()) {
    Fatal("UITreeView::AddNode: font is not set");
  }
  const Handle<UITreeNode> node = parent.AddChild<UITreeNode>();
  node.Get().Setup(HandleOf<UITreeView>(*this), label);
  return node;
}
