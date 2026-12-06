#ifndef __UI_SCROLL_VIEW
#define __UI_SCROLL_VIEW

#include "core/Handle.h"
#include "ui/UIContainer.h"

namespace zorynth {
class UIScrollView : public UIContainer {
public:
  static constexpr float DefaultScrollStep = 32.f;

  UIScrollView();

  void Describe(FieldVisitor &visitor) override;

  void SetScrollStep(float scrollStep);
  float GetScrollStep() const { return m_scrollStep; }

  void ScrollTo(float scroll);
  void ScrollBy(float delta) { ScrollTo(m_scroll + delta); }
  float GetScroll() const { return m_scroll; }
  float GetContentHeight() const { return m_contentHeight; }

protected:
  void LayoutChildren() override;
  bool OnScroll(float delta) override;

private:
  float ClampScroll(float scroll) const;
  void LayoutScrolledChildren();
  void RevealFocusedDescendant();

  float m_scrollStep = DefaultScrollStep;
  float m_scroll = 0.f;
  float m_contentHeight = 0.f;
  Handle<UIElement> m_revealedElement;
};
} // namespace zorynth

#endif // __UI_SCROLL_VIEW
