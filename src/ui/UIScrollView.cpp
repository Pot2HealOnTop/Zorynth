#include "ui/UIScrollView.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "ui/UIElementType.h"

namespace {
REGISTER_UI_ELEMENT(UIScrollView);

zorynth::Handle<zorynth::UIElement>
FindFocusedDescendant(zorynth::UIElement &element) {
  for (std::size_t index = 0; index < element.GetChildCount(); index++) {
    zorynth::UIElement &child = element.GetChild(index).Get();
    if (child.IsFocused()) {
      return element.GetChild(index);
    }
    const zorynth::Handle<zorynth::UIElement> found =
        FindFocusedDescendant(child);
    if (found.IsValid()) {
      return found;
    }
  }
  return {};
}

float ComputeRevealOffset(sf::FloatRect view, sf::FloatRect target) {
  const float viewBottom = view.position.y + view.size.y;
  const float targetBottom = target.position.y + target.size.y;
  if (target.position.y < view.position.y) {
    return target.position.y - view.position.y;
  }
  if (targetBottom > viewBottom) {
    return targetBottom - viewBottom;
  }
  return 0.f;
}
} // namespace

zorynth::UIScrollView::UIScrollView() : UIContainer(Axis::Vertical) {
  SetClippingChildren(true);
}

void zorynth::UIScrollView::Describe(FieldVisitor &visitor) {
  UIContainer::Describe(visitor);
  float scrollStep = m_scrollStep;
  visitor.Field("scroll_step", scrollStep);
  SetScrollStep(scrollStep);
}

void zorynth::UIScrollView::SetScrollStep(float scrollStep) {
  if (scrollStep <= 0.f) {
    Fatal("UIScrollView::SetScrollStep: scroll step must be positive");
  }
  m_scrollStep = scrollStep;
}

void zorynth::UIScrollView::ScrollTo(float scroll) {
  m_scroll = ClampScroll(scroll);
  LayoutScrolledChildren();
}

void zorynth::UIScrollView::LayoutChildren() {
  LayoutScrolledChildren();
  const float clampedScroll = ClampScroll(m_scroll);
  if (clampedScroll != m_scroll) {
    m_scroll = clampedScroll;
    LayoutScrolledChildren();
  }
  RevealFocusedDescendant();
}

bool zorynth::UIScrollView::OnScroll(float delta) {
  if (m_contentHeight <= GetRect().size.y) {
    return false;
  }
  ScrollBy(-delta * m_scrollStep);
  return true;
}

float zorynth::UIScrollView::ClampScroll(float scroll) const {
  const float maximum = m_contentHeight - GetRect().size.y;
  if (scroll > maximum) {
    scroll = maximum;
  }
  return scroll < 0.f ? 0.f : scroll;
}

void zorynth::UIScrollView::LayoutScrolledChildren() {
  sf::FloatRect scrolledRect = GetRect();
  scrolledRect.position.y -= m_scroll;
  m_contentHeight = LayoutChildrenIn(scrolledRect);
}

void zorynth::UIScrollView::RevealFocusedDescendant() {
  const Handle<UIElement> focused = FindFocusedDescendant(*this);
  if (focused == m_revealedElement) {
    return;
  }
  m_revealedElement = focused;
  if (focused.IsValid()) {
    sf::FloatRect innerRect = GetRect();
    innerRect.position.y += GetPadding();
    innerRect.size.y -= 2.f * GetPadding();
    ScrollBy(ComputeRevealOffset(innerRect, focused.Get().GetRect()));
  }
}
