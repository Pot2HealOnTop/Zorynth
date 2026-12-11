#include "components/MaxHealthStatComponent.h"
#include "components/HealthComponent.h"
#include "components/StatsComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(MaxHealthStatComponent);

namespace {
constexpr float MinMaxHealth = 1.f;

float ComputeHealthRatio(const zorynth::HealthComponent &health) {
  const float maxHealth = health.GetMaxHealth();
  return maxHealth > 0.f ? health.GetHealth() / maxHealth : 1.f;
}
} // namespace

zorynth::MaxHealthStatComponent::MaxHealthStatComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::MaxHealthStatComponent::Initialize(const GameContext &) {
  if (!m_health.IsValid()) {
    Fatal("MaxHealthStatComponent::Initialize: no health to drive");
  }
  m_base = m_health.Get().GetMaxHealth();
  m_watcher.Reset();
}

void zorynth::MaxHealthStatComponent::Update(const GameContext &) {
  const StatsComponent *stats = m_watcher.FindChange(GetOwner().Get());
  if (stats == nullptr || !m_health.IsValid()) {
    return;
  }
  HealthComponent &health = m_health.Get();
  const float healthRatio = ComputeHealthRatio(health);
  const float appliedMaxHealth = stats->Apply(Stat::MaxHealth, m_base);
  const float maxHealth =
      appliedMaxHealth > MinMaxHealth ? appliedMaxHealth : MinMaxHealth;
  health.SetMaxHealth(maxHealth);
  if (!health.IsDead()) {
    health.SetHealth(maxHealth * healthRatio);
  }
}

void zorynth::MaxHealthStatComponent::CleanUp(const GameContext &) {
  m_watcher.Reset();
}

void zorynth::MaxHealthStatComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
}

void zorynth::MaxHealthStatComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("MaxHealthStatComponent::SetHealth: health owned by another entity");
  }
  m_health = health;
}
