#ifndef __UI_CONTAINER
#define __UI_CONTAINER

#include "ui/UIElement.h"
#include <SFML/Graphics/Rect.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class FieldVisitor;

class UIContainer : public UIElement {
public:
  enum class Axis { Horizontal, Vertical };

  void Describe(FieldVisitor &visitor) override;

  void SetPadding(float padding);
  float GetPadding() const { return m_padding; }

  void SetSpacing(float spacing);
  float GetSpacing() const { return m_spacing; }

  Axis GetAxis() const { return m_axis; }

protected:
  explicit UIContainer(Axis axis) : m_axis(axis) {}

  sf::Vector2f ComputeContentSize() const override;
  void LayoutChildren() override;
  float LayoutChildrenIn(sf::FloatRect rect);

private:
  float GetLength(sf::Vector2f size) const;
  float ComputeBaseLength(const UIElement &child) const;
  float ComputeFlexLength(const UIElement &child, float baseLength,
                          float freeLength, float totalFlex) const;
  sf::FloatRect ComputeSlot(sf::FloatRect innerRect, float offset,
                            const UIElement &child, float length) const;

  Axis m_axis;
  float m_padding = 0.f;
  float m_spacing = 0.f;
};

class VerticalContainer : public UIContainer {
public:
  VerticalContainer() : UIContainer(Axis::Vertical) {}
};

class HorizontalContainer : public UIContainer {
public:
  HorizontalContainer() : UIContainer(Axis::Horizontal) {}
};
} // namespace zorynth

#endif // __UI_CONTAINER
