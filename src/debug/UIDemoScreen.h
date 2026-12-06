#ifndef __UI_DEMO_SCREEN
#define __UI_DEMO_SCREEN

#include "core/Handle.h"
#include "ui/IUIButtonListener.h"
#include "ui/UIScreen.h"
#include <string_view>

namespace zorynth {
class UIButton;
template <typename T> class ValueDataSource;

class UIDemoScreen : public UIScreen, public IUIButtonListener {
public:
  static constexpr int ProgressStepCount = 10;
  static constexpr std::string_view ProgressSourceName = "demo.progress";

  void OnButtonPressed(UIButton &button) override;

protected:
  void OnInitialize(const GameContext &context) override;
  void OnCancel() override { Close(); }

private:
  Handle<UIButton> FindButton(std::string_view name);
  ValueDataSource<float> &FindProgressSource() const;
  void ChangeProgress(int stepDelta);

  Handle<UIButton> m_decreaseButton;
  Handle<UIButton> m_increaseButton;
  Handle<UIButton> m_closeButton;
  int m_progressStep = 0;
};
} // namespace zorynth

#endif // __UI_DEMO_SCREEN
