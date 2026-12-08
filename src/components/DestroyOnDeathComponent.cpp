#include "components/DestroyOnDeathComponent.h"
#include "components/ColliderComponent.h"
#include "components/HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(DestroyOnDeathComponent);

zorynth::DestroyOnDeathComponent::DestroyOnDeathComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DestroyOnDeathComponent::Initialize(const GameContext &) {
  if (!m_health.IsValid()) {
    Fatal("DestroyOnDeathComponent::Initialize: no health to listen to");
  }
  m_health.Get().Subscribe(HandleOf(*this));
  if (m_collider.IsValid()) {
    m_collider.Get().SetEnabled(true);
  }
}

void zorynth::DestroyOnDeathComponent::Update(const GameContext &) {}

void zorynth::DestroyOnDeathComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
}

void zorynth::DestroyOnDeathComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<ColliderComponent> collider = m_collider;
  visitor.Field("collider", collider);
  SetCollider(collider);
}

void zorynth::DestroyOnDeathComponent::OnDeath(Handle<HealthComponent>) {
  if (m_collider.IsValid()) {
    m_collider.Get().SetEnabled(false);
  }
  GetOwner().Get().Destroy();
}

void zorynth::DestroyOnDeathComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("DestroyOnDeathComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}

void zorynth::DestroyOnDeathComponent::SetCollider(
    Handle<ColliderComponent> collider) {
  if (collider.IsValid() && collider.Get().GetOwner() != GetOwner()) {
    Fatal("DestroyOnDeathComponent::SetCollider: collider owned by another "
          "entity");
  }
  m_collider = collider;
}
