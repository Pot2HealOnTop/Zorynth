#include "components/BossHealthPublisherComponent.h"
#include "components/HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "data/BossDataSourceKeys.h"
#include "data/DataSourceRegistry.h"

REGISTER_COMPONENT(BossHealthPublisherComponent);

zorynth::BossHealthPublisherComponent::BossHealthPublisherComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::BossHealthPublisherComponent::Initialize(
    const GameContext &context) {
  m_healthSource = context.DataSources.AcquireValue(BossHealth);
  m_maxHealthSource = context.DataSources.AcquireValue(BossMaxHealth);
  m_activeSource = context.DataSources.AcquireValue(BossActive);
  Publish();
}

void zorynth::BossHealthPublisherComponent::Update(const GameContext &) {
  Publish();
}

void zorynth::BossHealthPublisherComponent::CleanUp(const GameContext &) {
  if (m_activeSource.IsValid()) {
    m_activeSource->Set(false);
  }
  m_healthSource.Reset();
  m_maxHealthSource.Reset();
  m_activeSource.Reset();
}

void zorynth::BossHealthPublisherComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
}

void zorynth::BossHealthPublisherComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("BossHealthPublisherComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}

void zorynth::BossHealthPublisherComponent::Publish() {
  if (!m_health.IsValid() || !m_healthSource.IsValid()) {
    return;
  }
  const HealthComponent &health = m_health.Get();
  m_maxHealthSource->Set(health.GetMaxHealth());
  m_healthSource->Set(health.GetHealth());
  m_activeSource->Set(!health.IsDead());
}
