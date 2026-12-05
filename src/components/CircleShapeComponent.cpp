#include "components/CircleShapeComponent.h"

zorynth::CircleShapeComponent::CircleShapeComponent(Handle<Entity> owner)
    : RenderableComponent(owner) {}

void zorynth::CircleShapeComponent::Initialize_impl(const GameContext &) {}

void zorynth::CircleShapeComponent::Update(const GameContext &) {}

void zorynth::CircleShapeComponent::CleanUp_impl(const GameContext &) {}

void zorynth::CircleShapeComponent::SetRadius(float radius) {
  m_shape.setRadius(radius);
  m_shape.setOrigin({radius, radius});
}

void zorynth::CircleShapeComponent::SetColor(sf::Color color) {
  m_shape.setFillColor(color);
}
