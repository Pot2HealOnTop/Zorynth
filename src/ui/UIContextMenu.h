#ifndef __UI_CONTEXT_MENU
#define __UI_CONTEXT_MENU

#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIPanel.h"
#include <SFML/System/Vector2.hpp>
#include <string_view>

namespace zorynth {
class UIButton;
class ZObject;

class UIContextMenu : public UIPanel, public IUIButtonListener {
public:
  static constexpr int MaxActions = 16;
  static constexpr float DefaultRowHeight = 24.f;
  static constexpr float DefaultWidth = 200.f;
  static constexpr unsigned DefaultCharacterSize = 14;
  static constexpr float LabelMargin = 8.f;
  static constexpr std::string_view ElementName = "context_menu";
  static constexpr sf::Color DefaultBackgroundColor{15, 15, 20};

  UIContextMenu();

  static Handle<UIContextMenu> FindFrom(UIElement &element);

  void Describe(FieldVisitor &visitor) override;

  void Open(sf::Vector2f point, Handle<ZObject> listener);
  void AddAction(std::string_view label);
  void Close();
  bool IsOpen() const { return m_listener.IsValid(); }
  int GetActionCount() const { return m_actionCount; }

  void OnButtonPressed(UIButton &button) override;

protected:
  void OnUpdate(const GameContext &context) override;

private:
  void PlaceInParent();

  Handle<ZObject> m_listener;
  Handle<UIButton> m_actions[MaxActions]{};
  int m_actionCount = 0;
  sf::Vector2f m_point;
  bool m_isClosingOnNextUpdate = false;
  AssetHandle<FontAsset> m_font;
  unsigned m_characterSize = DefaultCharacterSize;
  float m_rowHeight = DefaultRowHeight;
  float m_width = DefaultWidth;
};
} // namespace zorynth

#endif // __UI_CONTEXT_MENU
