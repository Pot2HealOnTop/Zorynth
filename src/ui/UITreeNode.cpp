#include "ui/UITreeNode.h"
#include "core/Fatal.h"
#include "ui/UIButton.h"
#include "ui/UIText.h"
#include "ui/UITreeView.h"
#include <SFML/Graphics/Rect.hpp>

namespace {
constexpr float LabelMargin = 4.f;

zorynth::Handle<zorynth::UIText> AddButtonText(zorynth::UIButton &button,
                                               const zorynth::UITreeView &tree,
                                               sf::Vector2f alignment) {
  const zorynth::Handle<zorynth::UIText> text =
      button.AddChild<zorynth::UIText>();
  text.Get().SetFont(tree.GetFont());
  text.Get().SetCharacterSize(tree.GetCharacterSize());
  text.Get().SetAlignment(alignment);
  return text;
}

zorynth::UITreeNode *AsNode(zorynth::UIElement &element) {
  return dynamic_cast<zorynth::UITreeNode *>(&element);
}
} // namespace

zorynth::Handle<zorynth::UITreeNode>
zorynth::UITreeNode::AddNode(std::string_view label) {
  if (!m_tree.IsValid()) {
    Fatal("UITreeNode::AddNode: the node is not in a tree view");
  }
  const Handle<UITreeNode> node = m_tree.Get().CreateNode(*this, label);
  node.Get().SetVisible(m_isExpanded);
  RefreshToggle();
  return node;
}

void zorynth::UITreeNode::SetLabel(std::string_view label) {
  m_labelText.Get().SetString(label);
}

std::string_view zorynth::UITreeNode::GetLabel() const {
  return m_labelText.Get().GetString();
}

std::string zorynth::UITreeNode::GetPath() const {
  const Handle<const UIElement> parent = GetParent();
  const UITreeNode *parentNode =
      parent.IsValid() ? dynamic_cast<const UITreeNode *>(&parent.Get())
                       : nullptr;
  if (parentNode == nullptr) {
    return std::string(GetLabel());
  }
  return parentNode->GetPath() + std::string(PathSeparator) +
         std::string(GetLabel());
}

void zorynth::UITreeNode::SetExpanded(bool isExpanded) {
  m_isExpanded = isExpanded;
  for (std::size_t index = FirstChildNodeIndex; index < GetChildCount();
       index++) {
    GetChild(index).Get().SetVisible(isExpanded);
  }
  RefreshToggle();
}

void zorynth::UITreeNode::OnButtonPressed(UIButton &button) {
  if (&button == &m_toggle.Get()) {
    SetExpanded(!m_isExpanded);
  } else if (&button == &m_labelButton.Get()) {
    m_tree.Get().Select(HandleOf<UITreeNode>(*this));
  }
}

void zorynth::UITreeNode::LayoutChildren() {
  if (!m_tree.IsValid()) {
    UIElement::LayoutChildren();
    return;
  }
  const sf::FloatRect rect = GetRect();
  const float rowHeight = m_tree.Get().GetRowHeight();
  const float indent = m_tree.Get().GetIndent();
  PlaceChild(0, sf::FloatRect(rect.position, {rowHeight, rowHeight}));
  PlaceChild(1, sf::FloatRect({rect.position.x + rowHeight, rect.position.y},
                              {rect.size.x - rowHeight, rowHeight}));
  float top = rect.position.y + rowHeight;
  for (std::size_t index = FirstChildNodeIndex; index < GetChildCount();
       index++) {
    const UIElement &child = GetChild(index).Get();
    if (!child.IsVisible()) {
      continue;
    }
    PlaceChild(index, sf::FloatRect({rect.position.x + indent, top},
                                    {rect.size.x - indent, child.GetSize().y}));
    top += child.GetSize().y;
  }
}

void zorynth::UITreeNode::Setup(Handle<UITreeView> tree,
                                std::string_view label) {
  m_tree = tree;
  const UITreeView &view = tree.Get();
  m_toggle = AddChild<UIButton>();
  m_toggle.Get().SetNormalColor(sf::Color::Transparent);
  m_toggle.Get().Subscribe(HandleOf<ZObject>(*this));
  m_toggleText = AddButtonText(m_toggle.Get(), view, {0.5f, 0.5f});
  m_labelButton = AddChild<UIButton>();
  m_labelButton.Get().Subscribe(HandleOf<ZObject>(*this));
  m_labelText = AddButtonText(m_labelButton.Get(), view, {0.f, 0.5f});
  m_labelText.Get().SetPosition({LabelMargin, 0.f});
  SetSelected(false);
  SetLabel(label);
  RefreshToggle();
}

float zorynth::UITreeNode::MeasureContentWidth() const {
  if (!m_tree.IsValid()) {
    return UIElement::MeasureContentWidth();
  }
  const float indent = m_tree.Get().GetIndent();
  float width =
      m_tree.Get().GetRowHeight() + m_labelButton.Get().MeasureContentWidth();
  for (std::size_t index = FirstChildNodeIndex; index < GetChildCount();
       index++) {
    const UIElement &child = GetChild(index).Get();
    if (!child.IsVisible()) {
      continue;
    }
    const float childWidth = indent + child.MeasureContentWidth();
    if (childWidth > width) {
      width = childWidth;
    }
  }
  return width;
}

float zorynth::UITreeNode::RefreshHeight() {
  float height = m_tree.Get().GetRowHeight();
  for (std::size_t index = FirstChildNodeIndex; index < GetChildCount();
       index++) {
    UITreeNode *child = AsNode(GetChild(index).Get());
    if (child != nullptr && child->IsVisible()) {
      height += child->RefreshHeight();
    }
  }
  SetSize({0.f, height});
  return height;
}

void zorynth::UITreeNode::RefreshToggle() {
  if (!HasChildNodes()) {
    m_toggleText.Get().SetString("");
  } else {
    m_toggleText.Get().SetString(m_isExpanded ? "-" : "+");
  }
  m_toggle.Get().SetFocusable(HasChildNodes());
}

void zorynth::UITreeNode::SetSelected(bool isSelected) {
  m_labelButton.Get().SetNormalColor(
      isSelected ? m_tree.Get().GetSelectedColor() : sf::Color::Transparent);
}
