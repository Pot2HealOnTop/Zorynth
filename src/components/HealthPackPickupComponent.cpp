#include "components/HealthPackPickupComponent.h"
#include "audio/SoundManager.h"
#include "components/ColliderComponent.h"
#include "components/HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"

REGISTER_COMPONENT(HealthPackPickupComponent);

zorynth::HealthPackPickupComponent::HealthPackPickupComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::HealthPackPickupComponent::Initialize(
    const GameContext &context) {
  if (!m_collider.IsValid()) {
    Fatal("HealthPackPickupComponent::Initialize: no collider");
  }
  m_isCollected = false;
  m_sounds = &context.Sounds;
  context.Physics.Subscribe(m_collider, HandleOf(*this));
}

void zorynth::HealthPackPickupComponent::Update(const GameContext &) {}

void zorynth::HealthPackPickupComponent::CleanUp(const GameContext &context) {
  if (m_collider.IsValid()) {
    context.Physics.Unsubscribe(m_collider, HandleOf(*this));
  }
  m_isCollected = false;
}

void zorynth::HealthPackPickupComponent::Describe(FieldVisitor &visitor) {
  Handle<ColliderComponent> collider = m_collider;
  visitor.Field("collider", collider);
  SetCollider(collider);
  float healFraction = m_healFraction;
  visitor.Field("heal_fraction", healFraction);
  SetHealFraction(healFraction);
  visitor.Field("sound", m_sound);
}

void zorynth::HealthPackPickupComponent::SetCollider(
    Handle<ColliderComponent> collider) {
  if (collider.IsValid() && collider.Get().GetOwner() != GetOwner()) {
    Fatal("HealthPackPickupComponent::SetCollider: collider owned by another "
          "entity");
  }
  m_collider = collider;
}

void zorynth::HealthPackPickupComponent::SetHealFraction(float fraction) {
  if (fraction <= 0.f || fraction > 1.f) {
    Fatal("HealthPackPickupComponent::SetHealFraction: fraction must be in "
          "(0, 1]");
  }
  m_healFraction = fraction;
}

void zorynth::HealthPackPickupComponent::OnBeginOverlap(
    const CollisionEvent &event) {
  if (m_isCollected || !event.OtherEntity.IsValid()) {
    return;
  }
  const Handle<HealthComponent> health =
      event.OtherEntity.Get().GetComponent<HealthComponent>();
  if (!health.IsValid()) {
    return;
  }
  const float maxHealth = health.Get().GetMaxHealth();
  if (maxHealth <= 0.f) {
    Fatal("HealthPackPickupComponent::OnBeginOverlap: player max health must "
          "be positive");
  }
  const float currentHealth = health.Get().GetHealth();
  if (currentHealth >= maxHealth) {
    return;
  }
  health.Get().SetHealth(currentHealth + maxHealth * m_healFraction);
  if (m_sounds != nullptr && m_sound.IsValid()) {
    m_sounds->Play(m_sound);
  }
  m_isCollected = true;
  GetOwner().Get().Destroy();
}
