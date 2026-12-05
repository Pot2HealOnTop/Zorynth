#include "ui/UIProgressBar.h"
#include "core/FieldVisitor.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

namespace {
const zorynth::UIElementRegistration<zorynth::UIProgressBar>
    Registration("UIProgressBar");

void DrawRect(sf::RenderTarget &target, sf::RenderStates states,
              sf::FloatRect rect, sf::Color color) {
  sf::RectangleShape shape(rect.size);
  shape.setPosition(rect.position);
  shape.setFillColor(color);
  target.draw(shape, states);
}
} // namespace

void zorynth::UIProgressBar::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  float progress = m_progress;
  visitor.Field("progress", progress);
  SetProgress(progress);
  visitor.Field("background_color", m_backgroundColor);
  visitor.Field("fill_color", m_fillColor);
}

void zorynth::UIProgressBar::SetProgress(float progress) {
  if (!(progress >= 0.f && progress <= 1.f)) {
    Fatal("UIProgressBar::SetProgress: progress must be between 0 and 1");
  }
  m_progress = progress;
}

sf::FloatRect zorynth::UIProgressBar::GetFillRect() const {
  const sf::FloatRect rect = GetRect();
  return {rect.position, {rect.size.x * m_progress, rect.size.y}};
}

void zorynth::UIProgressBar::DrawSelf(sf::RenderTarget &target,
                                      sf::RenderStates states) const {
  DrawRect(target, states, GetRect(), m_backgroundColor);
  DrawRect(target, states, GetFillRect(), m_fillColor);
}
