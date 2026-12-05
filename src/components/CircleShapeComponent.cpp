#include "components/CircleShapeComponent.h"
#include "core/ComponentType.h"
#include "core/FieldVisitor.h"

namespace {
const zorynth::ComponentRegistration<zorynth::CircleShapeComponent>
    Registration("CircleShapeComponent");
} // namespace

zorynth::CircleShapeComponent::CircleShapeComponent(Handle<Entity> owner)
    : RenderableComponent(owner) {}

void zorynth::CircleShapeComponent::Initialize_impl(const GameContext &) {}

void zorynth::CircleShapeComponent::Update(const GameContext &) {}

void zorynth::CircleShapeComponent::CleanUp_impl(const GameContext &) {}

void zorynth::CircleShapeComponent::Describe(FieldVisitor &visitor) {
  RenderableComponent::Describe(visitor);
  float radius = m_shape.getRadius();
  visitor.Field("radius", radius);
  SetRadius(radius);
  sf::Color color = m_shape.getFillColor();
  visitor.Field("color", color);
  SetColor(color);
}

void zorynth::CircleShapeComponent::SetRadius(float radius) {
  m_shape.setRadius(radius);
  m_shape.setOrigin({radius, radius});
}

void zorynth::CircleShapeComponent::SetColor(sf::Color color) {
  m_shape.setFillColor(color);
}
