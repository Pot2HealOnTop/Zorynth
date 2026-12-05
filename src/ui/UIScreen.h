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

protected:
  virtual void OnCancel() {}

private:
  friend class UIRoot;

  bool m_isModal = false;
};
} // namespace zorynth

#endif // __UI_SCREEN
