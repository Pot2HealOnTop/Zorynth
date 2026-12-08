#ifndef __UI_TREE_VIEW
#define __UI_TREE_VIEW

#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "core/Handle.h"
#include "ui/UICommandList.h"
#include "ui/UIScrollView.h"
#include <SFML/Graphics/Color.hpp>
#include <string>
#include <string_view>

namespace zorynth {
class UITreeNode;

class UITreeView : public UIScrollView {
public:
  static constexpr unsigned DefaultCharacterSize = 16;
  static constexpr float DefaultRowHeight = 24.f;
  static constexpr float DefaultIndent = 16.f;
  static constexpr sf::Color DefaultSelectedColor{50, 80, 130};
  static constexpr int MaxCollapsedPaths = 256;

  void Describe(FieldVisitor &visitor) override;

  Handle<UITreeNode> AddNode(std::string_view label);
  void Clear();
  void ForgetCollapsed() { m_collapsedPathCount = 0; }

  void Select(Handle<UITreeNode> node);
  Handle<UITreeNode> GetSelected() const { return m_selected; }
  Handle<UITreeNode> FindNodeOf(UIElement &element) const;

  void SetFont(const AssetHandle<FontAsset> &font) { m_font = font; }
  const AssetHandle<FontAsset> &GetFont() const { return m_font; }

  void SetCharacterSize(unsigned characterSize);
  unsigned GetCharacterSize() const { return m_characterSize; }

  void SetRowHeight(float rowHeight);
  float GetRowHeight() const { return m_rowHeight; }

  void SetIndent(float indent);
  float GetIndent() const { return m_indent; }

  sf::Color GetSelectedColor() const { return m_selectedColor; }

protected:
  void OnInitialize(const GameContext &context) override;
  void OnCleanUp(const GameContext &context) override;
  void LayoutChildren() override;

private:
  friend class UITreeNode;

  Handle<UITreeNode> CreateNode(UIElement &parent, std::string_view label);
  void RememberCollapsed(const UITreeNode &node);
  bool WasCollapsed(const std::string &path) const;

  AssetHandle<FontAsset> m_font;
  unsigned m_characterSize = DefaultCharacterSize;
  float m_rowHeight = DefaultRowHeight;
  float m_indent = DefaultIndent;
  sf::Color m_selectedColor = DefaultSelectedColor;
  Handle<UITreeNode> m_selected;
  std::string m_collapsedPaths[MaxCollapsedPaths];
  int m_collapsedPathCount = 0;
  UICommandList m_onSelect;
};
} // namespace zorynth

#endif // __UI_TREE_VIEW
