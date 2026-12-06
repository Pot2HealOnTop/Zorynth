#ifndef __UI_DEMO_SCREEN
#define __UI_DEMO_SCREEN

#include "assets/AssetHandle.h"
#include "assets/FontAsset.h"
#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIScreen.h"
#include <SFML/System/Vector2.hpp>
#include <string_view>

namespace zorynth {
class UIButton;
class UIProgressBar;

class UIDemoScreen : public UIScreen, public IUIButtonListener {
public:
  static constexpr int ProgressStepCount = 10;

  UIDemoScreen() { SetModal(true); }

  void OnButtonPressed(UIButton &button) override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnCancel() override { Close(); }

private:
  Handle<UIElement> AddWindow();
  void AddTitle(UIElement &parent, std::string_view title);
  Handle<UIButton> AddButton(UIElement &parent, std::string_view label,
                             sf::Vector2f size);
  void AddLabel(UIElement &parent, std::string_view label,
                unsigned characterSize);
  void ChangeProgress(int stepDelta);

  AssetHandle<FontAsset> m_font;
  Handle<UIProgressBar> m_progressBar;
  Handle<UIButton> m_decreaseButton;
  Handle<UIButton> m_increaseButton;
  Handle<UIButton> m_closeButton;
  int m_progressStep = ProgressStepCount / 2;
};
} // namespace zorynth

#endif // __UI_DEMO_SCREEN
