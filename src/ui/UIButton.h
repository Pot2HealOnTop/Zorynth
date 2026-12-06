#ifndef __UI_BUTTON
#define __UI_BUTTON

#include "core/Handle.h"
#include "ui/UICommandList.h"
#include "ui/UIPanel.h"
#include <SFML/Graphics/Color.hpp>
#include <cstddef>

namespace zorynth {
class ZObject;

class UIButton : public UIPanel {
public:
  static constexpr std::size_t MaxListeners = 4;
  static constexpr sf::Color DefaultNormalColor{70, 70, 70};
  static constexpr sf::Color DefaultFocusedColor{140, 140, 140};

  UIButton();

  void Describe(FieldVisitor &visitor) override;

  void SetNormalColor(sf::Color color);
  sf::Color GetNormalColor() const { return m_normalColor; }

  void SetFocusedColor(sf::Color color);
  sf::Color GetFocusedColor() const { return m_focusedColor; }

  void Subscribe(Handle<ZObject> listener);
  void Unsubscribe(Handle<ZObject> listener);
  void Press();

protected:
  void OnInitialize(const GameContext &context) override;
  void OnCleanUp(const GameContext &context) override;
  void OnFocusGained() override { RefreshBackgroundColor(); }
  void OnFocusLost() override { RefreshBackgroundColor(); }
  void OnSubmit() override { Press(); }

private:
  void RefreshBackgroundColor();
  bool IsSubscribed(Handle<ZObject> listener) const;

  sf::Color m_normalColor = DefaultNormalColor;
  sf::Color m_focusedColor = DefaultFocusedColor;
  Handle<ZObject> m_listeners[MaxListeners]{};
  std::size_t m_listenerCount = 0;
  UICommandList m_onPress;
};
} // namespace zorynth

#endif // __UI_BUTTON
