#include "debug/DebugCheatComponent.h"
#include "components/ExperienceComponent.h"
#include "components/HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/InputManager.h"

REGISTER_COMPONENT(DebugCheatComponent);

zorynth::DebugCheatComponent::DebugCheatComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DebugCheatComponent::Initialize(const GameContext &) {
  m_oneShotModifier = StatsComponent::NoModifier;
}

void zorynth::DebugCheatComponent::Update(const GameContext &context) {
  const action::Debug &actions = context.Input.GetDebugActionMap();
  if (actions.ToggleInvincible.IsPressedThisFrame()) {
    ToggleInvincible();
  }
  if (actions.ToggleOneShot.IsPressedThisFrame()) {
    ToggleOneShot();
  }
  if (actions.LevelUp.IsPressedThisFrame()) {
    LevelUp();
  }
  if (actions.FullHeal.IsPressedThisFrame()) {
    FullHeal();
  }
}

void zorynth::DebugCheatComponent::CleanUp(const GameContext &) {
  RemoveOneShot();
  if (m_health.IsValid()) {
    m_health.Get().SetImmortal(false);
  }
}

void zorynth::DebugCheatComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<ExperienceComponent> experience = m_experience;
  visitor.Field("experience", experience);
  SetExperience(experience);
  Handle<StatsComponent> stats = m_stats;
  visitor.Field("stats", stats);
  SetStats(stats);
}

void zorynth::DebugCheatComponent::SetHealth(Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("DebugCheatComponent::SetHealth: health owned by another entity");
  }
  m_health = health;
}

void zorynth::DebugCheatComponent::SetExperience(
    Handle<ExperienceComponent> experience) {
  if (experience.IsValid() && experience.Get().GetOwner() != GetOwner()) {
    Fatal("DebugCheatComponent::SetExperience: experience owned by another "
          "entity");
  }
  m_experience = experience;
}

void zorynth::DebugCheatComponent::SetStats(Handle<StatsComponent> stats) {
  if (stats.IsValid() && stats.Get().GetOwner() != GetOwner()) {
    Fatal("DebugCheatComponent::SetStats: stats owned by another entity");
  }
  m_stats = stats;
}

void zorynth::DebugCheatComponent::ToggleInvincible() {
  if (m_health.IsValid()) {
    HealthComponent &health = m_health.Get();
    health.SetImmortal(!health.IsImmortal());
  }
}

void zorynth::DebugCheatComponent::ToggleOneShot() {
  if (!m_stats.IsValid()) {
    return;
  }
  if (m_oneShotModifier != StatsComponent::NoModifier) {
    RemoveOneShot();
    return;
  }
  m_oneShotModifier =
      m_stats.Get().AddModifier(Stat::Damage, 0.f, OneShotDamageMultiplier);
}

void zorynth::DebugCheatComponent::LevelUp() {
  if (m_experience.IsValid()) {
    ExperienceComponent &experience = m_experience.Get();
    experience.AddExperience(experience.GetRequiredExperience() -
                             experience.GetExperience());
  }
}

void zorynth::DebugCheatComponent::FullHeal() {
  if (m_health.IsValid() && !m_health.Get().IsDead()) {
    HealthComponent &health = m_health.Get();
    health.SetHealth(health.GetMaxHealth());
  }
}

void zorynth::DebugCheatComponent::RemoveOneShot() {
  if (m_oneShotModifier != StatsComponent::NoModifier && m_stats.IsValid()) {
    m_stats.Get().RemoveModifier(m_oneShotModifier);
  }
  m_oneShotModifier = StatsComponent::NoModifier;
}
