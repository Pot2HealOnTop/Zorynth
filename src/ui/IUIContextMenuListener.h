#ifndef __IUI_CONTEXT_MENU_LISTENER
#define __IUI_CONTEXT_MENU_LISTENER

namespace zorynth {
class IUIContextMenuListener {
public:
  virtual ~IUIContextMenuListener() = default;

  virtual void OnContextAction(int action) = 0;
};
} // namespace zorynth

#endif // __IUI_CONTEXT_MENU_LISTENER
