#include "ui/UIPanel.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RenderTarget.hpp>

namespace {
const zorynth::UIElementRegistration<zorynth::UIPanel> Registration("UIPanel");
} // namespace

void zorynth::UIPanel::Describe(FieldVisitor &visitor) {
  UIElement::Describe(visitor);
  visitor.Field("background_color", m_backgroundColor);
  visitor.Field("outline_color", m_outlineColor);
  float outlineThickness = m_outlineThickness;
  visitor.Field("outline_thickness", outlineThickness);
  SetOutlineThickness(outlineThickness);
  visitor.Field("texture", m_texture);
}

void zorynth::UIPanel::SetOutlineThickness(float thickness) {
  if (thickness < 0.f) {
    Fatal("UIPanel::SetOutlineThickness: thickness must not be negative");
  }
  m_outlineThickness = thickness;
}

void zorynth::UIPanel::DrawSelf(sf::RenderTarget &target,
                                sf::RenderStates states) const {
  const sf::FloatRect rect = GetRect();
  m_shape.setPosition(rect.position);
  m_shape.setSize(rect.size);
  m_shape.setFillColor(m_backgroundColor);
  m_shape.setOutlineColor(m_outlineColor);
  m_shape.setOutlineThickness(-m_outlineThickness);
  m_shape.setTexture(FindTexture(), true);
  target.draw(m_shape, states);
}

const sf::Texture *zorynth::UIPanel::FindTexture() const {
  if (!m_texture.IsValid()) {
    return nullptr;
  }
  return &m_texture->GetTexture();
}
