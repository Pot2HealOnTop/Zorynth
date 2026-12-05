#include "components/ContactHealComponent.h"
#include "components/ColliderComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"

namespace {
const zorynth::ComponentRegistration<zorynth::ContactHealComponent>
    Registration("ContactHealComponent");
} // namespace

zorynth::ContactHealComponent::ContactHealComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ContactHealComponent::SetCollider(
    Handle<ColliderComponent> collider) {
  if (collider.IsValid() && collider.Get().GetOwner() != GetOwner()) {
    Fatal("ContactHealComponent::SetCollider: collider owned by another "
          "entity");
  }
  m_collider = collider;
}

void zorynth::ContactHealComponent::Initialize(const GameContext &context) {
  context.Physics.Subscribe(m_collider, HandleOf(*this));
}

void zorynth::ContactHealComponent::Update(const GameContext &) {}

void zorynth::ContactHealComponent::CleanUp(const GameContext &context) {
  context.Physics.Unsubscribe(m_collider, HandleOf(*this));
}

void zorynth::ContactHealComponent::OnHit(const CollisionEvent &event) {
  if (!m_heal || !event.Other.IsValid() || !event.OtherEntity.IsValid()) {
    return;
  }
  if (event.Other.Get().GetProfile().Channel != m_targetChannel) {
    return;
  }
  m_heal->Apply(event.OtherEntity.Get().GetComponent<HealthComponent>());
}

void zorynth::ContactHealComponent::Describe(FieldVisitor &visitor) {
  Handle<ColliderComponent> collider = m_collider;
  visitor.Field("collider", collider);
  SetCollider(collider);
  visitor.Field("target_channel", m_targetChannel,
                physics::CollisionChannelNames);
  visitor.Field("heal", m_heal);
}
