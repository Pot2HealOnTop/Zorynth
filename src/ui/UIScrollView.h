#ifndef __UI_SCROLL_VIEW
#define __UI_SCROLL_VIEW

#include "core/Handle.h"
#include "ui/UIContainer.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>

namespace zorynth {
class UIScrollView : public UIContainer {
public:
  static constexpr float DefaultScrollStep = 32.f;
  static constexpr float DefaultScrollbarWidth = 8.f;
  static constexpr float MinThumbLength = 16.f;

  UIScrollView();

  void Describe(FieldVisitor &visitor) override;

  void SetScrollStep(float scrollStep);
  float GetScrollStep() const { return m_scrollStep; }
  void SetScrollbarWidth(float scrollbarWidth);
  float GetScrollbarWidth() const { return m_scrollbarWidth; }

  void ScrollTo(float scroll);
  void ScrollBy(float delta) { ScrollTo(m_scroll + delta); }
  float GetScroll() const { return m_scroll; }
  float GetContentHeight() const { return m_contentHeight; }
  bool HasVerticalOverflow() const;
  sf::FloatRect GetVerticalTrackRect() const;
  sf::FloatRect GetVerticalThumbRect() const;

protected:
  void LayoutChildren() override;
  bool OnScroll(float delta) override;
  bool OnPointerPressed(sf::Vector2f point) override;
  void OnPointerDragged(sf::Vector2f point) override;
  void DrawOverlay(sf::RenderTarget &target,
                   sf::RenderStates states) const override;

private:
  float ClampScroll(float scroll) const;
  float GetMaxScroll() const;
  void ScrollToThumbTop(float thumbTop);
  void LayoutScrolledChildren();
  sf::FloatRect ComputeScrolledRect(float reservedWidth) const;
  void RevealFocusedDescendant();

  float m_scrollStep = DefaultScrollStep;
  float m_scroll = 0.f;
  float m_contentHeight = 0.f;
  float m_scrollbarWidth = DefaultScrollbarWidth;
  sf::Color m_trackColor{255, 255, 255, 25};
  sf::Color m_thumbColor{255, 255, 255, 110};
  float m_thumbGrabOffset = 0.f;
  Handle<UIElement> m_revealedElement;
};
} // namespace zorynth

#endif // __UI_SCROLL_VIEW
