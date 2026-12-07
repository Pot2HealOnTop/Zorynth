#include "HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/IHealthListener.h"

REGISTER_COMPONENT(HealthComponent);

namespace {
zorynth::IHealthListener *AsListener(zorynth::ZObject &object) {
  return dynamic_cast<zorynth::IHealthListener *>(&object);
}
} // namespace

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
    NotifyDeath();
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

void zorynth::HealthComponent::Subscribe(Handle<ZObject> listener) {
  if (!listener.IsValid() || AsListener(listener.Get()) == nullptr) {
    Fatal("HealthComponent::Subscribe: listener does not implement "
          "IHealthListener");
  }
  for (int index = 0; index < m_listenerCount; index++) {
    if (m_listeners[index] == listener) {
      Fatal("HealthComponent::Subscribe: listener already subscribed");
    }
  }
  if (m_listenerCount >= MaxListeners) {
    Fatal("HealthComponent::Subscribe: listener capacity exceeded");
  }
  m_listeners[m_listenerCount] = listener;
  m_listenerCount++;
}

void zorynth::HealthComponent::Unsubscribe(Handle<ZObject> listener) {
  for (int index = 0; index < m_listenerCount; index++) {
    if (m_listeners[index] == listener) {
      for (int next = index + 1; next < m_listenerCount; next++) {
        m_listeners[next - 1] = m_listeners[next];
      }
      m_listenerCount--;
      m_listeners[m_listenerCount].Reset();
      return;
    }
  }
  Fatal("HealthComponent::Unsubscribe: listener not subscribed");
}

void zorynth::HealthComponent::NotifyDeath() {
  Handle<ZObject> listeners[MaxListeners]{};
  const int listenerCount = m_listenerCount;
  for (int index = 0; index < listenerCount; index++) {
    listeners[index] = m_listeners[index];
  }
  for (int index = 0; index < listenerCount; index++) {
    if (!listeners[index].IsValid()) {
      continue;
    }
    AsListener(listeners[index].Get())->OnDeath(HandleOf(*this));
  }
}
