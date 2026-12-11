#include "components/OverrideParentChannelComponent.h"
#include "components/ColliderComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(OverrideParentChannelComponent);

zorynth::OverrideParentChannelComponent::OverrideParentChannelComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::OverrideParentChannelComponent::Initialize(const GameContext &) {
  m_collider = FindParentCollider();
  if (!m_collider.IsValid()) {
    Fatal("OverrideParentChannelComponent::Initialize: the parent has no "
          "collider");
  }
  ColliderComponent &collider = m_collider.Get();
  m_originalChannel = collider.GetProfile().Channel;
  collider.SetChannel(m_channel);
}

void zorynth::OverrideParentChannelComponent::Update(const GameContext &) {}

void zorynth::OverrideParentChannelComponent::CleanUp(const GameContext &) {
  if (m_collider.IsValid()) {
    m_collider.Get().SetChannel(m_originalChannel);
  }
  m_collider = {};
}

void zorynth::OverrideParentChannelComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("channel", m_channel, physics::CollisionChannelNames);
}

void zorynth::OverrideParentChannelComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("OverrideParentChannelComponent::SetTransform: transform owned by "
          "another entity");
  }
  m_transform = transform;
}

zorynth::Handle<zorynth::ColliderComponent>
zorynth::OverrideParentChannelComponent::FindParentCollider() {
  if (!m_transform.IsValid()) {
    return {};
  }
  const Handle<Transform> parent = m_transform.Get().GetParent();
  if (!parent.IsValid()) {
    return {};
  }
  return parent.Get().GetOwner().Get().GetComponent<ColliderComponent>();
}
