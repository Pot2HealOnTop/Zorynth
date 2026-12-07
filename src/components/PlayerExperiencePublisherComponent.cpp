#include "components/PlayerExperiencePublisherComponent.h"
#include "components/ExperienceComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "data/DataSourceRegistry.h"
#include "data/PlayerDataSourceKeys.h"

REGISTER_COMPONENT(PlayerExperiencePublisherComponent);

zorynth::PlayerExperiencePublisherComponent::PlayerExperiencePublisherComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::PlayerExperiencePublisherComponent::Initialize(
    const GameContext &context) {
  m_levelSource = context.DataSources.AcquireValue(PlayerLevel);
  m_experienceSource = context.DataSources.AcquireValue(PlayerExperience);
  m_requiredExperienceSource =
      context.DataSources.AcquireValue(PlayerRequiredExperience);
  Publish();
}

void zorynth::PlayerExperiencePublisherComponent::Update(const GameContext &) {
  Publish();
}

void zorynth::PlayerExperiencePublisherComponent::CleanUp(const GameContext &) {
  m_levelSource.Reset();
  m_experienceSource.Reset();
  m_requiredExperienceSource.Reset();
}

void zorynth::PlayerExperiencePublisherComponent::SetExperience(
    Handle<ExperienceComponent> experience) {
  if (experience.IsValid() && experience.Get().GetOwner() != GetOwner()) {
    Fatal("PlayerExperiencePublisherComponent::SetExperience: experience "
          "owned by another entity");
  }
  m_experience = experience;
}

void zorynth::PlayerExperiencePublisherComponent::Describe(
    FieldVisitor &visitor) {
  Handle<ExperienceComponent> experience = m_experience;
  visitor.Field("experience", experience);
  SetExperience(experience);
}

void zorynth::PlayerExperiencePublisherComponent::Publish() {
  if (!m_experience.IsValid() || !m_levelSource.IsValid()) {
    return;
  }
  const ExperienceComponent &experience = m_experience.Get();
  m_levelSource->Set(static_cast<float>(experience.GetLevel()));
  m_requiredExperienceSource->Set(
      static_cast<float>(experience.GetRequiredExperience()));
  m_experienceSource->Set(static_cast<float>(experience.GetExperience()));
}
