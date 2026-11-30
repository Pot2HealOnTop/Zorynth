#include "components/RenderableComponent.h"
#include "components/Transform.h"
#include "core/Fatal.h"
#include <SFML/Graphics/RenderTarget.hpp>

zorynth::RenderableComponent::RenderableComponent(Handle<Entity> owner,
                                                  Handle<Transform> transform)
    : Component(owner) {
  SetTransform(transform);
}

void zorynth::RenderableComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("RenderableComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::RenderableComponent::Render(sf::RenderTarget &target) const {
  target.draw(*this);
}

void zorynth::RenderableComponent::draw(sf::RenderTarget &target,
                                        sf::RenderStates states) const {
  if (m_transform.IsValid()) {
    states.transform *= m_transform.Get().GetWorldMatrix();
  }
  target.draw(GetDrawable(), states);
}
