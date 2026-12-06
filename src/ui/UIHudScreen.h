#ifndef __UI_HUD_SCREEN
#define __UI_HUD_SCREEN

#include "core/Handle.h"
#include "ui/UIScreen.h"

namespace zorynth {
class UIProgressBar;

class UIHudScreen : public UIScreen {
public:
  Handle<UIProgressBar> GetHealthBar() const { return m_healthBar; }

protected:
  void OnInitialize(const GameContext &context) override;

private:
  Handle<UIProgressBar> m_healthBar;
};
} // namespace zorynth

#endif // __UI_HUD_SCREEN
