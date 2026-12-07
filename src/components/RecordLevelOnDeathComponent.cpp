#include "components/RecordLevelOnDeathComponent.h"
#include "components/ExperienceComponent.h"
#include "components/HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "data/DataSourceRegistry.h"
#include "data/RunDataSourceKeys.h"

REGISTER_COMPONENT(RecordLevelOnDeathComponent);

zorynth::RecordLevelOnDeathComponent::RecordLevelOnDeathComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::RecordLevelOnDeathComponent::Initialize(
    const GameContext &context) {
  if (!m_health.IsValid()) {
    Fatal("RecordLevelOnDeathComponent::Initialize: no health to listen to");
  }
  if (!m_experience.IsValid()) {
    Fatal("RecordLevelOnDeathComponent::Initialize: no experience to record");
  }
  m_reachedLevelSource =
      context.DataSources.AcquirePersistentValue(RunReachedLevel);
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::RecordLevelOnDeathComponent::Update(const GameContext &) {}

void zorynth::RecordLevelOnDeathComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
  m_reachedLevelSource.Reset();
}

void zorynth::RecordLevelOnDeathComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<ExperienceComponent> experience = m_experience;
  visitor.Field("experience", experience);
  SetExperience(experience);
}

void zorynth::RecordLevelOnDeathComponent::OnDeath(Handle<HealthComponent>) {
  if (!m_experience.IsValid() || !m_reachedLevelSource.IsValid()) {
    return;
  }
  m_reachedLevelSource->Set(static_cast<float>(m_experience.Get().GetLevel()));
}

void zorynth::RecordLevelOnDeathComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("RecordLevelOnDeathComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}

void zorynth::RecordLevelOnDeathComponent::SetExperience(
    Handle<ExperienceComponent> experience) {
  if (experience.IsValid() && experience.Get().GetOwner() != GetOwner()) {
    Fatal("RecordLevelOnDeathComponent::SetExperience: experience owned by "
          "another entity");
  }
  m_experience = experience;
}
