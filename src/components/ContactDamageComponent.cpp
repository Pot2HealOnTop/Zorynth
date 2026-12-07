#include "components/ContactDamageComponent.h"
#include "components/ColliderComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"

REGISTER_COMPONENT(ContactDamageComponent);

zorynth::ContactDamageComponent::ContactDamageComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ContactDamageComponent::SetCollider(
    Handle<ColliderComponent> collider) {
  if (collider.IsValid() && collider.Get().GetOwner() != GetOwner()) {
    Fatal("ContactDamageComponent::SetCollider: collider owned by another "
          "entity");
  }
  m_collider = collider;
}

void zorynth::ContactDamageComponent::Initialize(const GameContext &context) {
  context.Physics.Subscribe(m_collider, HandleOf(*this));
}

void zorynth::ContactDamageComponent::Update(const GameContext &context) {
  const float elapsed = context.ElapsedTime.asSeconds();
  for (int index = m_contactCount - 1; index >= 0; index--) {
    Contact &contact = m_contacts[index];
    if (!contact.Health.IsValid()) {
      RemoveContact(index);
      continue;
    }
    contact.Timer += elapsed;
    if (contact.Timer >= m_interval) {
      contact.Timer -= m_interval;
      m_damage->Apply(contact.Health, DirectionToward(contact.Health));
    }
  }
}

void zorynth::ContactDamageComponent::CleanUp(const GameContext &context) {
  context.Physics.Unsubscribe(m_collider, HandleOf(*this));
  m_contactCount = 0;
}

void zorynth::ContactDamageComponent::OnHit(const CollisionEvent &event) {
  if (!m_damage || !event.Other.IsValid() || !event.OtherEntity.IsValid()) {
    return;
  }
  if (event.Other.Get().GetProfile().Channel != m_targetChannel) {
    return;
  }
  const Handle<HealthComponent> health =
      event.OtherEntity.Get().GetComponent<HealthComponent>();
  if (!health.IsValid() || m_contactCount >= MaxContacts) {
    return;
  }
  m_damage->Apply(health, DirectionToward(health));
  m_contacts[m_contactCount] = {health, 0.f};
  m_contactCount++;
}

void zorynth::ContactDamageComponent::OnHitEnd(const CollisionEvent &event) {
  if (!event.OtherEntity.IsValid()) {
    return;
  }
  const Handle<HealthComponent> health =
      event.OtherEntity.Get().GetComponent<HealthComponent>();
  for (int index = m_contactCount - 1; index >= 0; index--) {
    if (m_contacts[index].Health == health) {
      RemoveContact(index);
    }
  }
}

void zorynth::ContactDamageComponent::SetInterval(float interval) {
  if (interval <= 0.f) {
    Fatal("ContactDamageComponent::SetInterval: interval must be positive");
  }
  m_interval = interval;
}

void zorynth::ContactDamageComponent::RemoveContact(int index) {
  m_contactCount--;
  m_contacts[index] = m_contacts[m_contactCount];
  m_contacts[m_contactCount] = {};
}

void zorynth::ContactDamageComponent::Describe(FieldVisitor &visitor) {
  Handle<ColliderComponent> collider = m_collider;
  visitor.Field("collider", collider);
  SetCollider(collider);
  visitor.Field("target_channel", m_targetChannel,
                physics::CollisionChannelNames);
  visitor.Field("damage", m_damage);
  float interval = m_interval;
  visitor.Field("interval", interval);
  SetInterval(interval);
}

sf::Vector2f zorynth::ContactDamageComponent::DirectionToward(
    Handle<HealthComponent> health) const {
  if (!m_collider.IsValid() || !health.IsValid()) {
    return {};
  }
  const Handle<const Transform> self = m_collider.Get().GetTransform();
  const Handle<Transform> target =
      health.Get().GetOwner().Get().GetComponent<Transform>();
  if (!self.IsValid() || !target.IsValid()) {
    return {};
  }
  const sf::Vector2f toTarget =
      target.Get().GetPosition() - self.Get().GetPosition();
  return toTarget == sf::Vector2f{} ? toTarget : toTarget.normalized();
}
