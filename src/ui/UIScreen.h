#ifndef __UI_SCREEN
#define __UI_SCREEN

#include "ui/UIElement.h"

namespace zorynth {
class FieldVisitor;

class UIScreen : public UIElement {
public:
  void Describe(FieldVisitor &visitor) override;

  void SetModal(bool isModal) { m_isModal = isModal; }
  bool IsModal() const { return m_isModal; }

  void Close() { m_isCloseRequested = true; }
  bool IsCloseRequested() const { return m_isCloseRequested; }

protected:
  virtual void OnCancel() {}

private:
  friend class UIRoot;

  bool m_isModal = false;
  bool m_isCloseRequested = false;
};
} // namespace zorynth

#endif // __UI_SCREEN
