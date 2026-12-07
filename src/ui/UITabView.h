#ifndef __UI_TAB_VIEW
#define __UI_TAB_VIEW

#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIElement.h"
#include <SFML/Graphics/Color.hpp>

namespace zorynth {
class UIButton;

class UITabView : public UIElement, public IUIButtonListener {
public:
  static constexpr int MaxPages = static_cast<int>(MaxChildren / 2);
  static constexpr unsigned DefaultCharacterSize = 16;
  static constexpr float DefaultTabHeight = 28.f;
  static constexpr float DefaultTabWidth = 120.f;
  static constexpr sf::Color SelectedTabColor{110, 110, 140};

  void Describe(FieldVisitor &visitor) override;

  void Select(int page);
  int GetSelected() const { return m_selected; }
  int GetPageCount() const { return m_pageCount; }

  void OnButtonPressed(UIButton &button) override;

protected:
  void OnInitialize(const GameContext &context) override;
  void LayoutChildren() override;

private:
  void AddTab(int page);

  AssetHandle<FontAsset> m_font;
  unsigned m_characterSize = DefaultCharacterSize;
  float m_tabHeight = DefaultTabHeight;
  float m_tabWidth = DefaultTabWidth;
  Handle<UIButton> m_tabs[MaxPages]{};
  int m_pageCount = 0;
  int m_selected = 0;
};
} // namespace zorynth

#endif // __UI_TAB_VIEW
