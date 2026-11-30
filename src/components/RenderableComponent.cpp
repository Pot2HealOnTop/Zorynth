#include "components/RenderableComponent.h"
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Transformable.hpp>

void zorynth::RenderableComponent::Render(sf::RenderTarget &target) const {
  target.draw(*this);
}

void zorynth::RenderableComponent::draw(sf::RenderTarget &target,
                                        sf::RenderStates states) const {
  target.draw(GetDrawable(), states);
}

void zorynth::RenderableComponent::SetPosition(sf::Vector2f position) {
  GetTransformable().setPosition(position);
}

sf::Vector2f zorynth::RenderableComponent::GetPosition() const {
  return GetTransformable().getPosition();
}

void zorynth::RenderableComponent::SetScale(sf::Vector2f scale) {
  GetTransformable().setScale(scale);
}

sf::Vector2f zorynth::RenderableComponent::GetScale() const {
  return GetTransformable().getScale();
}
