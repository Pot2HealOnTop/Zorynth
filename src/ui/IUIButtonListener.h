#ifndef __IUI_BUTTON_LISTENER
#define __IUI_BUTTON_LISTENER

namespace zorynth {
class UIButton;

class IUIButtonListener {
public:
  virtual ~IUIButtonListener() = default;

  virtual void OnButtonPressed(UIButton &button) = 0;
};
} // namespace zorynth

#endif // __IUI_BUTTON_LISTENER
