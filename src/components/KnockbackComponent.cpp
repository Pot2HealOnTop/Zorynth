#include "components/KnockbackComponent.h"
#include "components/HealthComponent.h"
#include "components/MovementComponent.h"
#include "core/ComponentType.h"
#include "core/DamageEvent.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(KnockbackComponent);

zorynth::KnockbackComponent::KnockbackComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::KnockbackComponent::Initialize(const GameContext &) {
  if (!m_health.IsValid()) {
    Fatal("KnockbackComponent::Initialize: no health to listen to");
  }
  if (!m_movement.IsValid()) {
    Fatal("KnockbackComponent::Initialize: no movement to push");
  }
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::KnockbackComponent::Update(const GameContext &) {}

void zorynth::KnockbackComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
}

void zorynth::KnockbackComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<MovementComponent> movement = m_movement;
  visitor.Field("movement", movement);
  SetMovement(movement);
  float resistance = m_resistance;
  visitor.Field("resistance", resistance);
  SetResistance(resistance);
}

void zorynth::KnockbackComponent::OnDamaged(Handle<HealthComponent>,
                                            const DamageEvent &event) {
  if (!m_movement.IsValid()) {
    return;
  }
  const float strength = event.Knockback * (1.f - m_resistance);
  m_movement.Get().AddImpulse(event.Direction * strength);
}

void zorynth::KnockbackComponent::SetHealth(Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("KnockbackComponent::SetHealth: health owned by another entity");
  }
  m_health = health;
}

void zorynth::KnockbackComponent::SetMovement(
    Handle<MovementComponent> movement) {
  if (movement.IsValid() && movement.Get().GetOwner() != GetOwner()) {
    Fatal("KnockbackComponent::SetMovement: movement owned by another entity");
  }
  m_movement = movement;
}

void zorynth::KnockbackComponent::SetResistance(float resistance) {
  if (resistance < 0.f || resistance > 1.f) {
    Fatal("KnockbackComponent::SetResistance: resistance must be in [0, 1]");
  }
  m_resistance = resistance;
}
