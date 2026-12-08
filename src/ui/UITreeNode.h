#ifndef __UI_TREE_NODE
#define __UI_TREE_NODE

#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIElement.h"
#include <cstddef>
#include <string>
#include <string_view>

namespace zorynth {
class UIButton;
class UIText;
class UITreeView;

class UITreeNode : public UIElement, public IUIButtonListener {
public:
  static constexpr std::size_t FirstChildNodeIndex = 2;
  static constexpr std::string_view PathSeparator = "/";

  Handle<UITreeNode> AddNode(std::string_view label);

  void SetLabel(std::string_view label);
  std::string_view GetLabel() const;
  std::string GetPath() const;

  void SetExpanded(bool isExpanded);
  bool IsExpanded() const { return m_isExpanded; }
  bool HasChildNodes() const { return GetChildCount() > FirstChildNodeIndex; }
  float MeasureContentWidth() const override;

  void OnButtonPressed(UIButton &button) override;

protected:
  void LayoutChildren() override;

private:
  friend class UITreeView;

  void Setup(Handle<UITreeView> tree, std::string_view label);
  float RefreshHeight();
  void RefreshToggle();
  void SetSelected(bool isSelected);

  Handle<UITreeView> m_tree;
  Handle<UIButton> m_toggle;
  Handle<UIText> m_toggleText;
  Handle<UIButton> m_labelButton;
  Handle<UIText> m_labelText;
  bool m_isExpanded = true;
};
} // namespace zorynth

#endif // __UI_TREE_NODE
