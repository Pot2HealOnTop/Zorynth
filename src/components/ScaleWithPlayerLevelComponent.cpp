#include "components/ScaleWithPlayerLevelComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "data/DataSourceRegistry.h"
#include "data/PlayerDataSourceKeys.h"

REGISTER_COMPONENT(ScaleWithPlayerLevelComponent);

zorynth::ScaleWithPlayerLevelComponent::ScaleWithPlayerLevelComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ScaleWithPlayerLevelComponent::Initialize(
    const GameContext &context) {
  if (!m_stats.IsValid()) {
    Fatal("ScaleWithPlayerLevelComponent::Initialize: no stats to scale");
  }
  m_level = context.DataSources.AcquireValue(PlayerLevel);
  AddModifiers(ReadLevelsAboveFirst());
  if (!m_isFollowingLevel) {
    m_level.Reset();
  }
}

void zorynth::ScaleWithPlayerLevelComponent::Update(const GameContext &) {
  if (!m_isFollowingLevel || !m_level.IsValid() || !m_stats.IsValid()) {
    return;
  }
  const int levelsAboveFirst = ReadLevelsAboveFirst();
  if (levelsAboveFirst != m_appliedLevelsAboveFirst) {
    AddModifiers(levelsAboveFirst);
  }
}

void zorynth::ScaleWithPlayerLevelComponent::CleanUp(const GameContext &) {
  RemoveModifiers();
  m_level.Reset();
}

void zorynth::ScaleWithPlayerLevelComponent::Describe(FieldVisitor &visitor) {
  Handle<StatsComponent> stats = m_stats;
  visitor.Field("stats", stats);
  SetStats(stats);
  float healthPerLevel = m_healthPerLevel;
  visitor.Field("health_per_level", healthPerLevel);
  SetHealthPerLevel(healthPerLevel);
  float damagePerLevel = m_damagePerLevel;
  visitor.Field("damage_per_level", damagePerLevel);
  SetDamagePerLevel(damagePerLevel);
  float speedPerLevel = m_speedPerLevel;
  visitor.Field("speed_per_level", speedPerLevel);
  SetSpeedPerLevel(speedPerLevel);
  float maxSpeedMultiplier = m_maxSpeedMultiplier;
  visitor.Field("max_speed_multiplier", maxSpeedMultiplier);
  SetMaxSpeedMultiplier(maxSpeedMultiplier);
  bool isFollowingLevel = m_isFollowingLevel;
  visitor.Field("follow_level", isFollowingLevel);
  SetFollowingLevel(isFollowingLevel);
}

void zorynth::ScaleWithPlayerLevelComponent::SetStats(
    Handle<StatsComponent> stats) {
  if (stats.IsValid() && stats.Get().GetOwner() != GetOwner()) {
    Fatal("ScaleWithPlayerLevelComponent::SetStats: stats owned by another "
          "entity");
  }
  m_stats = stats;
}

void zorynth::ScaleWithPlayerLevelComponent::SetHealthPerLevel(
    float healthPerLevel) {
  CheckNotNegative(healthPerLevel, "ScaleWithPlayerLevelComponent::"
                                   "SetHealthPerLevel: negative value");
  m_healthPerLevel = healthPerLevel;
}

void zorynth::ScaleWithPlayerLevelComponent::SetDamagePerLevel(
    float damagePerLevel) {
  CheckNotNegative(damagePerLevel, "ScaleWithPlayerLevelComponent::"
                                   "SetDamagePerLevel: negative value");
  m_damagePerLevel = damagePerLevel;
}

void zorynth::ScaleWithPlayerLevelComponent::SetSpeedPerLevel(
    float speedPerLevel) {
  CheckNotNegative(speedPerLevel, "ScaleWithPlayerLevelComponent::"
                                  "SetSpeedPerLevel: negative value");
  m_speedPerLevel = speedPerLevel;
}

void zorynth::ScaleWithPlayerLevelComponent::SetMaxSpeedMultiplier(
    float maxSpeedMultiplier) {
  if (maxSpeedMultiplier < 1.f) {
    Fatal("ScaleWithPlayerLevelComponent::SetMaxSpeedMultiplier: must be at "
          "least 1");
  }
  m_maxSpeedMultiplier = maxSpeedMultiplier;
}

int zorynth::ScaleWithPlayerLevelComponent::ReadLevelsAboveFirst() const {
  const int playerLevel = static_cast<int>(m_level->GetValue());
  return playerLevel > 1 ? playerLevel - 1 : 0;
}

void zorynth::ScaleWithPlayerLevelComponent::AddModifiers(
    int levelsAboveFirst) {
  RemoveModifiers();
  m_appliedLevelsAboveFirst = levelsAboveFirst;
  const float levels = static_cast<float>(levelsAboveFirst);
  StatsComponent &stats = m_stats.Get();
  m_healthModifier =
      stats.AddModifier(Stat::MaxHealth, 0.f, 1.f + m_healthPerLevel * levels);
  m_damageModifier =
      stats.AddModifier(Stat::Damage, 0.f, 1.f + m_damagePerLevel * levels);
  m_speedModifier =
      stats.AddModifier(Stat::Speed, 0.f, ComputeSpeedMultiplier(levels));
}

void zorynth::ScaleWithPlayerLevelComponent::RemoveModifiers() {
  RemoveModifier(m_healthModifier);
  RemoveModifier(m_damageModifier);
  RemoveModifier(m_speedModifier);
}

void zorynth::ScaleWithPlayerLevelComponent::RemoveModifier(int &modifier) {
  if (modifier != StatsComponent::NoModifier && m_stats.IsValid()) {
    m_stats.Get().RemoveModifier(modifier);
  }
  modifier = StatsComponent::NoModifier;
}

float zorynth::ScaleWithPlayerLevelComponent::ComputeSpeedMultiplier(
    float levels) const {
  const float speedMultiplier = 1.f + m_speedPerLevel * levels;
  return speedMultiplier < m_maxSpeedMultiplier ? speedMultiplier
                                                : m_maxSpeedMultiplier;
}

void zorynth::ScaleWithPlayerLevelComponent::CheckNotNegative(
    float value, const char *message) {
  if (value < 0.f) {
    Fatal(message);
  }
}
