#ifndef __UI_DEMO_SCREEN
#define __UI_DEMO_SCREEN

#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIScreen.h"
#include <string_view>

namespace zorynth {
class UIButton;
class UIProgressBar;

class UIDemoScreen : public UIScreen, public IUIButtonListener {
public:
  static constexpr int ProgressStepCount = 10;

  void OnButtonPressed(UIButton &button) override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnCancel() override { Close(); }

private:
  Handle<UIButton> FindButton(std::string_view name);
  void ChangeProgress(int stepDelta);

  Handle<UIProgressBar> m_progressBar;
  Handle<UIButton> m_decreaseButton;
  Handle<UIButton> m_increaseButton;
  Handle<UIButton> m_closeButton;
  int m_progressStep = ProgressStepCount / 2;
};
} // namespace zorynth

#endif // __UI_DEMO_SCREEN
