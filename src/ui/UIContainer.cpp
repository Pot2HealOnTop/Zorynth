#include "ui/UIContainer.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "ui/UIElementType.h"

namespace {
REGISTER_UI_ELEMENT(VerticalContainer);
REGISTER_UI_ELEMENT(HorizontalContainer);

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

sf::Vector2f zorynth::UIContainer::ComputeContentSize() const {
  float length = 0.f;
  float thickness = 0.f;
  int placedCount = 0;
  for (std::size_t index = 0; index < GetChildCount(); index++) {
    const UIElement &child = GetChild(index).Get();
    if (!child.IsVisible()) {
      continue;
    }
    const sf::Vector2f childSize = child.GetMeasuredMinSize();
    const sf::Vector2f declaredSize = child.GetSize();
    const float childLength =
        m_axis == Axis::Vertical ? childSize.y : childSize.x;
    const float declaredLength =
        m_axis == Axis::Vertical ? declaredSize.y : declaredSize.x;
    const float childThickness =
        m_axis == Axis::Vertical ? childSize.x : childSize.y;
    length += childLength > declaredLength ? childLength : declaredLength;
    thickness = childThickness > thickness ? childThickness : thickness;
    placedCount++;
  }
  if (placedCount > 0) {
    length += static_cast<float>(placedCount - 1) * m_spacing;
  }
  const sf::Vector2f padding{2.f * m_padding, 2.f * m_padding};
  return padding + (m_axis == Axis::Vertical ? sf::Vector2f{thickness, length}
                                             : sf::Vector2f{length, thickness});
}

void zorynth::UIContainer::LayoutChildren() { LayoutChildrenIn(GetRect()); }

float zorynth::UIContainer::LayoutChildrenIn(sf::FloatRect rect) {
  const sf::FloatRect innerRect = Shrink(rect, m_padding);
  float baseLengths[MaxChildren]{};
  float usedLength = 0.f;
  float totalFlex = 0.f;
  for (std::size_t index = 0; index < GetChildCount(); index++) {
    const UIElement &child = GetChild(index).Get();
    if (!child.IsVisible()) {
      continue;
    }
    baseLengths[index] = ComputeBaseLength(child);
    usedLength += baseLengths[index] + m_spacing;
    totalFlex += child.GetFlex();
  }
  const float freeLength = GetLength(innerRect.size) - usedLength + m_spacing;
  float offset = 0.f;
  bool hasPlacedChild = false;
  for (std::size_t index = 0; index < GetChildCount(); index++) {
    const UIElement &child = GetChild(index).Get();
    if (!child.IsVisible()) {
      continue;
    }
    const float length =
        ComputeFlexLength(child, baseLengths[index], freeLength, totalFlex);
    const sf::FloatRect slot = ComputeSlot(innerRect, offset, child, length);
    PlaceChild(index, slot);
    const float slotLength =
        m_axis == Axis::Vertical ? slot.size.y : slot.size.x;
    offset += slotLength + m_spacing;
    hasPlacedChild = true;
  }
  const float contentLength = hasPlacedChild ? offset - m_spacing : 0.f;
  return contentLength + 2.f * m_padding;
}

float zorynth::UIContainer::GetLength(sf::Vector2f size) const {
  return m_axis == Axis::Vertical ? size.y : size.x;
}

float zorynth::UIContainer::ComputeBaseLength(const UIElement &child) const {
  return GetLength(child.ApplySizeConstraints(child.GetSize()));
}

float zorynth::UIContainer::ComputeFlexLength(const UIElement &child,
                                              float baseLength,
                                              float freeLength,
                                              float totalFlex) const {
  if (child.GetFlex() <= 0.f || freeLength <= 0.f) {
    return baseLength;
  }
  const float grownLength =
      baseLength + freeLength * child.GetFlex() / totalFlex;
  const sf::Vector2f grownSize = m_axis == Axis::Vertical
                                     ? sf::Vector2f{0.f, grownLength}
                                     : sf::Vector2f{grownLength, 0.f};
  return GetLength(child.ApplySizeConstraints(grownSize));
}

sf::FloatRect zorynth::UIContainer::ComputeSlot(sf::FloatRect innerRect,
                                                float offset,
                                                const UIElement &child,
                                                float length) const {
  if (m_axis == Axis::Vertical) {
    const float width = child.ApplySizeConstraints({innerRect.size.x, 0.f}).x;
    return sf::FloatRect({innerRect.position.x, innerRect.position.y + offset},
                         {width, length});
  }
  const float height = child.ApplySizeConstraints({0.f, innerRect.size.y}).y;
  return sf::FloatRect({innerRect.position.x + offset, innerRect.position.y},
                       {length, height});
}
