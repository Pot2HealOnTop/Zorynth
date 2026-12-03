#include "HealthComponent.h"

zorynth::HealthComponent::HealthComponent(Handle<Entity> owner)
    : Component(owner), m_health(0), m_maxHealth(100) {}

float zorynth::HealthComponent::GetHealth() const { return m_health; }

void zorynth::HealthComponent::SetHealth(float health) {
  health = health > 0 ? health : 0;
  health = health <= m_maxHealth ? health : m_maxHealth;
  m_health = health;
}

float zorynth::HealthComponent::GetMaxHealth() const { return m_maxHealth; }

void zorynth::HealthComponent::SetMaxHealth(float maxHealth) {
  m_maxHealth = maxHealth;
  SetHealth(m_health);
}

float zorynth::HealthComponent::GetHealthPercentage() const {
  return m_health / m_maxHealth;
}
