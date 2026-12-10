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

sf::Vector2f ComputeThumb(float trackStart, float trackLength, float viewLength,
                          float contentLength, float scroll) {
  float thumbLength = trackLength * viewLength / contentLength;
  if (thumbLength < zorynth::UIScrollView::MinThumbLength) {
    thumbLength = zorynth::UIScrollView::MinThumbLength;
  }
  const float maxScroll = contentLength - viewLength;
  const float travel = trackLength - thumbLength;
  return {trackStart + travel * scroll / maxScroll, thumbLength};
}

float ClampToRange(float value, float maximum) {
  if (value > maximum) {
    value = maximum;
  }
  return value < 0.f ? 0.f : value;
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
  visitor.Field("horizontal_scroll", m_isHorizontalScrollEnabled);
}

void zorynth::UIScrollView::SetScrollStep(float scrollStep) {
  if (scrollStep <= 0.f) {
    Fatal("UIScrollView::SetScrollStep: scroll step must be positive");
  }
  m_scrollStep = scrollStep;
}

void zorynth::UIScrollView::SetScrollbarWidth(float scrollbarWidth) {
  if (scrollbarWidth < 0.f) {
    Fatal("UIScrollView::SetScrollbarWidth: width must not be negative");
  }
  m_scrollbarWidth = scrollbarWidth;
}

void zorynth::UIScrollView::ScrollTo(float scroll) {
  m_scroll = ClampScroll(scroll);
  LayoutScrolledChildren();
}

void zorynth::UIScrollView::ScrollHorizontallyTo(float scroll) {
  m_horizontalScroll = ClampHorizontalScroll(scroll);
  LayoutScrolledChildren();
}

sf::Vector2f zorynth::UIScrollView::GetViewSize() const {
  sf::Vector2f size = GetRect().size;
  if (m_hasVerticalBar) {
    size.x -= m_scrollbarWidth;
  }
  if (m_hasHorizontalBar) {
    size.y -= m_scrollbarWidth;
  }
  return size;
}

bool zorynth::UIScrollView::HasVerticalOverflow() const {
  return m_contentHeight > GetViewSize().y;
}

bool zorynth::UIScrollView::HasHorizontalOverflow() const {
  return m_isHorizontalScrollEnabled && m_contentWidth > GetViewSize().x;
}

sf::FloatRect zorynth::UIScrollView::GetVerticalTrackRect() const {
  const sf::FloatRect rect = GetRect();
  return sf::FloatRect(
      {rect.position.x + rect.size.x - m_scrollbarWidth, rect.position.y},
      {m_scrollbarWidth, GetViewSize().y});
}

sf::FloatRect zorynth::UIScrollView::GetVerticalThumbRect() const {
  sf::FloatRect thumb = GetVerticalTrackRect();
  if (!HasVerticalOverflow()) {
    return thumb;
  }
  const sf::Vector2f span =
      ComputeThumb(thumb.position.y, thumb.size.y, GetViewSize().y,
                   m_contentHeight, m_scroll);
  thumb.position.y = span.x;
  thumb.size.y = span.y;
  return thumb;
}

sf::FloatRect zorynth::UIScrollView::GetHorizontalTrackRect() const {
  const sf::FloatRect rect = GetRect();
  return sf::FloatRect(
      {rect.position.x, rect.position.y + rect.size.y - m_scrollbarWidth},
      {GetViewSize().x, m_scrollbarWidth});
}

sf::FloatRect zorynth::UIScrollView::GetHorizontalThumbRect() const {
  sf::FloatRect thumb = GetHorizontalTrackRect();
  if (!HasHorizontalOverflow()) {
    return thumb;
  }
  const sf::Vector2f span =
      ComputeThumb(thumb.position.x, thumb.size.x, GetViewSize().x,
                   m_contentWidth, m_horizontalScroll);
  thumb.position.x = span.x;
  thumb.size.x = span.y;
  return thumb;
}

void zorynth::UIScrollView::LayoutChildren() {
  LayoutScrolledChildren();
  const float clampedScroll = ClampScroll(m_scroll);
  const float clampedHorizontalScroll =
      ClampHorizontalScroll(m_horizontalScroll);
  if (clampedScroll != m_scroll ||
      clampedHorizontalScroll != m_horizontalScroll) {
    m_scroll = clampedScroll;
    m_horizontalScroll = clampedHorizontalScroll;
    LayoutScrolledChildren();
  }
  RevealFocusedDescendant();
}

bool zorynth::UIScrollView::OnScroll(float delta) {
  if (!HasVerticalOverflow()) {
    return OnHorizontalScroll(delta);
  }
  ScrollBy(-delta * m_scrollStep);
  return true;
}

bool zorynth::UIScrollView::OnHorizontalScroll(float delta) {
  if (!HasHorizontalOverflow()) {
    return false;
  }
  ScrollHorizontallyBy(-delta * m_scrollStep);
  return true;
}

bool zorynth::UIScrollView::OnPointerPressed(sf::Vector2f point) {
  if (m_scrollbarWidth <= 0.f) {
    return false;
  }
  const bool isOnVerticalTrack =
      HasVerticalOverflow() && GetVerticalTrackRect().contains(point);
  const bool isOnHorizontalTrack =
      HasHorizontalOverflow() && GetHorizontalTrackRect().contains(point);
  if (!isOnVerticalTrack && !isOnHorizontalTrack) {
    return false;
  }
  m_isDraggingHorizontalThumb = isOnHorizontalTrack;
  const float pointCoordinate = isOnHorizontalTrack ? point.x : point.y;
  sf::FloatRect thumb =
      isOnHorizontalTrack ? GetHorizontalThumbRect() : GetVerticalThumbRect();
  if (!thumb.contains(point)) {
    const float thumbLength = isOnHorizontalTrack ? thumb.size.x : thumb.size.y;
    ScrollToThumbStart(pointCoordinate - thumbLength / 2.f,
                       isOnHorizontalTrack);
    thumb =
        isOnHorizontalTrack ? GetHorizontalThumbRect() : GetVerticalThumbRect();
  }
  m_thumbGrabOffset =
      pointCoordinate -
      (isOnHorizontalTrack ? thumb.position.x : thumb.position.y);
  return true;
}

void zorynth::UIScrollView::OnPointerDragged(sf::Vector2f point) {
  const float pointCoordinate = m_isDraggingHorizontalThumb ? point.x : point.y;
  ScrollToThumbStart(pointCoordinate - m_thumbGrabOffset,
                     m_isDraggingHorizontalThumb);
}

void zorynth::UIScrollView::DrawOverlay(sf::RenderTarget &target,
                                        sf::RenderStates states) const {
  if (m_scrollbarWidth <= 0.f) {
    return;
  }
  if (HasVerticalOverflow()) {
    DrawRect(target, states, GetVerticalTrackRect(), m_trackColor);
    DrawRect(target, states, GetVerticalThumbRect(), m_thumbColor);
  }
  if (HasHorizontalOverflow()) {
    DrawRect(target, states, GetHorizontalTrackRect(), m_trackColor);
    DrawRect(target, states, GetHorizontalThumbRect(), m_thumbColor);
  }
}

void zorynth::UIScrollView::ScrollToThumbStart(float thumbStart,
                                               bool isHorizontal) {
  if (isHorizontal) {
    const sf::FloatRect track = GetHorizontalTrackRect();
    const float travel = track.size.x - GetHorizontalThumbRect().size.x;
    if (travel > 0.f) {
      ScrollHorizontallyTo((thumbStart - track.position.x) / travel *
                           GetMaxHorizontalScroll());
    }
    return;
  }
  const sf::FloatRect track = GetVerticalTrackRect();
  const float travel = track.size.y - GetVerticalThumbRect().size.y;
  if (travel > 0.f) {
    ScrollTo((thumbStart - track.position.y) / travel * GetMaxScroll());
  }
}

float zorynth::UIScrollView::GetMaxScroll() const {
  return m_contentHeight - GetViewSize().y;
}

float zorynth::UIScrollView::GetMaxHorizontalScroll() const {
  return m_contentWidth - GetViewSize().x;
}

float zorynth::UIScrollView::ClampScroll(float scroll) const {
  return ClampToRange(scroll, GetMaxScroll());
}

float zorynth::UIScrollView::ClampHorizontalScroll(float scroll) const {
  if (!m_isHorizontalScrollEnabled) {
    return 0.f;
  }
  return ClampToRange(scroll, GetMaxHorizontalScroll());
}

void zorynth::UIScrollView::LayoutScrolledChildren() {
  PrepareScrolledChildren();
  m_contentWidth = m_isHorizontalScrollEnabled ? MeasureChildrenWidth() : 0.f;
  m_hasVerticalBar = false;
  m_hasHorizontalBar = HasHorizontalOverflow();
  m_contentHeight = LayoutChildrenIn(ComputeScrolledRect());
  if (!HasVerticalOverflow()) {
    return;
  }
  m_hasVerticalBar = true;
  m_hasHorizontalBar = HasHorizontalOverflow();
  m_contentHeight = LayoutChildrenIn(ComputeScrolledRect());
}

float zorynth::UIScrollView::MeasureChildrenWidth() const {
  float width = 0.f;
  for (std::size_t index = 0; index < GetChildCount(); index++) {
    const UIElement &child = GetChild(index).Get();
    if (!child.IsVisible()) {
      continue;
    }
    const float childWidth = child.MeasureContentWidth();
    if (childWidth > width) {
      width = childWidth;
    }
  }
  return width + 2.f * GetPadding();
}

sf::FloatRect zorynth::UIScrollView::ComputeScrolledRect() const {
  sf::FloatRect scrolledRect = GetRect();
  const sf::Vector2f viewSize = GetViewSize();
  scrolledRect.position.y -= m_scroll;
  scrolledRect.position.x -= m_horizontalScroll;
  scrolledRect.size.x =
      m_contentWidth > viewSize.x ? m_contentWidth : viewSize.x;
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
    innerRect.size.y = GetViewSize().y;
    innerRect.position.y += GetPadding();
    innerRect.size.y -= 2.f * GetPadding();
    ScrollBy(ComputeRevealOffset(innerRect, focused.Get().GetRect()));
  }
}
