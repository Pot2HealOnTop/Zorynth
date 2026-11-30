#include "components/CircleShapeComponent.h"
#include <SFML/Graphics/RenderTarget.hpp>

zorynth::CircleShapeComponent::CircleShapeComponent(Handle<Entity> owner,
                                                            float radius,
                                                            sf::Color color)
    : Component(owner), m_shape(radius) {
  m_shape.setFillColor(color);
  m_shape.setOrigin({radius, radius});
}

void zorynth::CircleShapeComponent::Initialize(const GameContext &) {}

void zorynth::CircleShapeComponent::Update(const GameContext &) {}

void zorynth::CircleShapeComponent::Render(sf::RenderTarget &target) const {
  target.draw(m_shape);
}

void zorynth::CircleShapeComponent::CleanUp(const GameContext &) {}

void zorynth::CircleShapeComponent::SetPosition(sf::Vector2f position) {
  m_shape.setPosition(position);
}

sf::Vector2f zorynth::CircleShapeComponent::GetPosition() const {
  return m_shape.getPosition();
}
