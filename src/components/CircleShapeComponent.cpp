#include "components/CircleShapeComponent.h"

zorynth::CircleShapeComponent::CircleShapeComponent(Handle<Entity> owner,
                                                    Handle<Transform> transform,
                                                    float radius,
                                                    sf::Color color)
    : RenderableComponent(owner, transform), m_shape(radius) {
  m_shape.setFillColor(color);
  m_shape.setOrigin({radius, radius});
}

void zorynth::CircleShapeComponent::Initialize(const GameContext &) {}

void zorynth::CircleShapeComponent::Update(const GameContext &) {}

void zorynth::CircleShapeComponent::CleanUp(const GameContext &) {}
