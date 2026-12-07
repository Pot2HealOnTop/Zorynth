#include "components/RenderableComponent.h"
#include "components/Transform.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/RenderManager.h"
#include <SFML/Graphics/RenderTarget.hpp>

zorynth::RenderableComponent::RenderableComponent(Handle<Entity> owner)
    : Component(owner) {}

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

void zorynth::RenderableComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  int zOrder = m_zOrder;
  visitor.Field("z_order", zOrder);
  SetZOrder(zOrder);
  visitor.Field("visible", m_isVisible);
}

void zorynth::RenderableComponent::SetZOrder(int zOrder) {
  if (zOrder == m_zOrder) {
    return;
  }
  m_zOrder = zOrder;
  m_isZOrderDirty = true;
}

zorynth::Handle<const zorynth::Transform>
zorynth::RenderableComponent::GetDrawTransform() const {
  return m_transform;
}

sf::FloatRect zorynth::RenderableComponent::GetWorldBounds() const {
  const sf::FloatRect bounds = GetDrawableBounds();
  const Handle<const Transform> drawTransform = GetDrawTransform();
  if (!drawTransform.IsValid()) {
    return bounds;
  }
  return drawTransform.Get().GetWorldMatrix().transformRect(bounds);
}

void zorynth::RenderableComponent::draw(sf::RenderTarget &target,
                                        sf::RenderStates states) const {
  if (!m_isVisible) {
    return;
  }
  const Handle<const Transform> drawTransform = GetDrawTransform();
  if (drawTransform.IsValid()) {
    states.transform *= drawTransform.Get().GetWorldMatrix();
  }
  target.draw(GetDrawable(), states);
}
