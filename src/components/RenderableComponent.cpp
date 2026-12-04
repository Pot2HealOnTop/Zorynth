#include "components/RenderableComponent.h"
#include "components/Transform.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "core/RenderManager.h"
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

void zorynth::RenderableComponent::Initialize(const GameContext &context) {
  context.Renderer.Register(HandleOf(*this));
  Initialize_impl(context);
}

void zorynth::RenderableComponent::CleanUp(const GameContext &context) {
  CleanUp_impl(context);
  context.Renderer.Unregister(HandleOf(*this));
}

void zorynth::RenderableComponent::SetZOrder(int zOrder) {
  if (zOrder == m_zOrder) {
    return;
  }
  m_zOrder = zOrder;
  m_isZOrderDirty = true;
}

void zorynth::RenderableComponent::draw(sf::RenderTarget &target,
                                        sf::RenderStates states) const {
  if (!m_isVisible) {
    return;
  }
  if (m_transform.IsValid()) {
    states.transform *= m_transform.Get().GetWorldMatrix();
  }
  target.draw(GetDrawable(), states);
}
