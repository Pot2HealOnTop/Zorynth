#include "components/PlayerHealthPublisherComponent.h"
#include "components/HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "data/DataSourceRegistry.h"
#include "data/PlayerDataSourceKeys.h"

namespace {
const zorynth::ComponentRegistration<zorynth::PlayerHealthPublisherComponent>
    Registration("PlayerHealthPublisherComponent");
} // namespace

zorynth::PlayerHealthPublisherComponent::PlayerHealthPublisherComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::PlayerHealthPublisherComponent::Initialize(
    const GameContext &context) {
  m_healthSource = context.DataSources.AcquireValue(PlayerHealth);
  m_maxHealthSource = context.DataSources.AcquireValue(PlayerMaxHealth);
  Publish();
}

void zorynth::PlayerHealthPublisherComponent::Update(const GameContext &) {
  Publish();
}

void zorynth::PlayerHealthPublisherComponent::CleanUp(const GameContext &) {
  m_healthSource.Reset();
  m_maxHealthSource.Reset();
}

void zorynth::PlayerHealthPublisherComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("PlayerHealthPublisherComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}

void zorynth::PlayerHealthPublisherComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
}

void zorynth::PlayerHealthPublisherComponent::Publish() {
  if (!m_health.IsValid() || !m_healthSource.IsValid()) {
    return;
  }
  const HealthComponent &health = m_health.Get();
  m_maxHealthSource->Set(health.GetMaxHealth());
  m_healthSource->Set(health.GetHealth());
}
