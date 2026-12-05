#include "ui/UIContainer.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "ui/UIElementType.h"

namespace {
const zorynth::UIElementRegistration<zorynth::VerticalContainer>
    VerticalRegistration("VerticalContainer");
const zorynth::UIElementRegistration<zorynth::HorizontalContainer>
    HorizontalRegistration("HorizontalContainer");

sf::FloatRect Shrink(sf::FloatRect rect, float margin) {
  const sf::Vector2f marginSize{margin, margin};
  return sf::FloatRect(rect.position + marginSize,
                       rect.size - 2.f * marginSize);
}
} // namespace

void zorynth::UIContainer::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  float padding = m_padding;
  float spacing = m_spacing;
  visitor.Field("padding", padding);
  visitor.Field("spacing", spacing);
  SetPadding(padding);
  SetSpacing(spacing);
}

void zorynth::UIContainer::SetPadding(float padding) {
  if (padding < 0.f) {
    Fatal("UIContainer::SetPadding: padding must not be negative");
  }
  m_padding = padding;
}

void zorynth::UIContainer::SetSpacing(float spacing) {
  if (spacing < 0.f) {
    Fatal("UIContainer::SetSpacing: spacing must not be negative");
  }
  m_spacing = spacing;
}

void zorynth::UIContainer::LayoutChildren() {
  const sf::FloatRect innerRect = Shrink(GetRect(), m_padding);
  float offset = 0.f;
  for (std::size_t index = 0; index < GetChildCount(); index++) {
    const UIElement &child = GetChild(index).Get();
    if (!child.IsVisible()) {
      continue;
    }
    const sf::FloatRect slot = ComputeSlot(innerRect, offset, child.GetSize());
    PlaceChild(index, slot);
    const float slotLength =
        m_axis == Axis::Vertical ? slot.size.y : slot.size.x;
    offset += slotLength + m_spacing;
  }
}

sf::FloatRect zorynth::UIContainer::ComputeSlot(sf::FloatRect innerRect,
                                                float offset,
                                                sf::Vector2f childSize) const {
  if (m_axis == Axis::Vertical) {
    return sf::FloatRect({innerRect.position.x, innerRect.position.y + offset},
                         {innerRect.size.x, childSize.y});
  }
  return sf::FloatRect({innerRect.position.x + offset, innerRect.position.y},
                       {childSize.x, innerRect.size.y});
}
