#include "ui/UIScrollView.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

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

void DrawRect(sf::RenderTarget &target, sf::RenderStates states,
              sf::FloatRect rect, sf::Color color) {
  sf::RectangleShape shape(rect.size);
  shape.setPosition(rect.position);
  shape.setFillColor(color);
  target.draw(shape, states);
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
  float scrollbarWidth = m_scrollbarWidth;
  visitor.Field("scrollbar_width", scrollbarWidth);
  SetScrollbarWidth(scrollbarWidth);
  visitor.Field("track_color", m_trackColor);
  visitor.Field("thumb_color", m_thumbColor);
}

void zorynth::UIScrollView::SetScrollbarWidth(float scrollbarWidth) {
  if (scrollbarWidth < 0.f) {
    Fatal("UIScrollView::SetScrollbarWidth: width must not be negative");
  }
  m_scrollbarWidth = scrollbarWidth;
}

bool zorynth::UIScrollView::HasVerticalOverflow() const {
  return m_contentHeight > GetRect().size.y;
}

sf::FloatRect zorynth::UIScrollView::GetVerticalTrackRect() const {
  const sf::FloatRect rect = GetRect();
  return sf::FloatRect(
      {rect.position.x + rect.size.x - m_scrollbarWidth, rect.position.y},
      {m_scrollbarWidth, rect.size.y});
}

sf::FloatRect zorynth::UIScrollView::GetVerticalThumbRect() const {
  sf::FloatRect thumb = GetVerticalTrackRect();
  if (!HasVerticalOverflow()) {
    return thumb;
  }
  const float trackLength = thumb.size.y;
  float thumbLength = trackLength * trackLength / m_contentHeight;
  if (thumbLength < MinThumbLength) {
    thumbLength = MinThumbLength;
  }
  thumb.position.y += (trackLength - thumbLength) * m_scroll / GetMaxScroll();
  thumb.size.y = thumbLength;
  return thumb;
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
  if (!HasVerticalOverflow()) {
    return false;
  }
  ScrollBy(-delta * m_scrollStep);
  return true;
}

bool zorynth::UIScrollView::OnPointerPressed(sf::Vector2f point) {
  if (!HasVerticalOverflow() || m_scrollbarWidth <= 0.f ||
      !GetVerticalTrackRect().contains(point)) {
    return false;
  }
  sf::FloatRect thumb = GetVerticalThumbRect();
  if (!thumb.contains(point)) {
    ScrollToThumbTop(point.y - thumb.size.y / 2.f);
    thumb = GetVerticalThumbRect();
  }
  m_thumbGrabOffset = point.y - thumb.position.y;
  return true;
}

void zorynth::UIScrollView::OnPointerDragged(sf::Vector2f point) {
  ScrollToThumbTop(point.y - m_thumbGrabOffset);
}

void zorynth::UIScrollView::DrawOverlay(sf::RenderTarget &target,
                                        sf::RenderStates states) const {
  if (!HasVerticalOverflow() || m_scrollbarWidth <= 0.f) {
    return;
  }
  DrawRect(target, states, GetVerticalTrackRect(), m_trackColor);
  DrawRect(target, states, GetVerticalThumbRect(), m_thumbColor);
}

void zorynth::UIScrollView::ScrollToThumbTop(float thumbTop) {
  const sf::FloatRect track = GetVerticalTrackRect();
  const float thumbTravel = track.size.y - GetVerticalThumbRect().size.y;
  if (thumbTravel <= 0.f) {
    return;
  }
  ScrollTo((thumbTop - track.position.y) / thumbTravel * GetMaxScroll());
}

float zorynth::UIScrollView::GetMaxScroll() const {
  return m_contentHeight - GetRect().size.y;
}

float zorynth::UIScrollView::ClampScroll(float scroll) const {
  const float maximum = GetMaxScroll();
  if (scroll > maximum) {
    scroll = maximum;
  }
  return scroll < 0.f ? 0.f : scroll;
}

void zorynth::UIScrollView::LayoutScrolledChildren() {
  m_contentHeight = LayoutChildrenIn(ComputeScrolledRect(0.f));
  if (HasVerticalOverflow()) {
    m_contentHeight = LayoutChildrenIn(ComputeScrolledRect(m_scrollbarWidth));
  }
}

sf::FloatRect
zorynth::UIScrollView::ComputeScrolledRect(float reservedWidth) const {
  sf::FloatRect scrolledRect = GetRect();
  scrolledRect.position.y -= m_scroll;
  scrolledRect.size.x -= reservedWidth;
  return scrolledRect;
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
