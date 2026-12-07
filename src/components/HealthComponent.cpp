#include "HealthComponent.h"
#include "core/ComponentType.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(HealthComponent);

zorynth::HealthComponent::HealthComponent(Handle<Entity> owner)
    : Component(owner), m_health(0), m_maxHealth(100) {}

void zorynth::HealthComponent::Initialize(const GameContext &) {}

void zorynth::HealthComponent::Update(const GameContext &) {}

void zorynth::HealthComponent::CleanUp(const GameContext &) {}

float zorynth::HealthComponent::GetHealth() const { return m_health; }

void zorynth::HealthComponent::SetHealth(float health) {
  if (m_isDead) {
    return;
  }
  health = health > 0 ? health : 0;
  health = health <= m_maxHealth ? health : m_maxHealth;
  const bool isKilled = m_health > 0 && health <= 0;
  m_health = health;
  if (isKilled) {
    m_isDead = true;
  }
}

float zorynth::HealthComponent::GetMaxHealth() const { return m_maxHealth; }

void zorynth::HealthComponent::SetMaxHealth(float maxHealth) {
  m_maxHealth = maxHealth;
  SetHealth(m_health);
}

float zorynth::HealthComponent::GetHealthPercentage() const {
  return m_health / m_maxHealth;
}

void zorynth::HealthComponent::Describe(FieldVisitor &visitor) {
  float maxHealth = m_maxHealth;
  visitor.Field("max_health", maxHealth);
  SetMaxHealth(maxHealth);
  float health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
}
