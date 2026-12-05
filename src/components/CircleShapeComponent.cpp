#include "components/CircleShapeComponent.h"

zorynth::CircleShapeComponent::CircleShapeComponent(Handle<Entity> owner,
                                                    Handle<Transform> transform,
                                                    float radius,
                                                    sf::Color color)
    : RenderableComponent(owner), m_shape(radius) {
  SetTransform(transform);
  m_shape.setFillColor(color);
  m_shape.setOrigin({radius, radius});
}

void zorynth::CircleShapeComponent::Initialize_impl(const GameContext &) {}

void zorynth::CircleShapeComponent::Update(const GameContext &) {}

void zorynth::CircleShapeComponent::CleanUp_impl(const GameContext &) {}
