#include "components/ExperienceComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(ExperienceComponent);

zorynth::ExperienceComponent::ExperienceComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ExperienceComponent::Initialize(const GameContext &) {}

void zorynth::ExperienceComponent::Update(const GameContext &) {}

void zorynth::ExperienceComponent::CleanUp(const GameContext &) {}

void zorynth::ExperienceComponent::Describe(FieldVisitor &visitor) {
  int baseRequiredExperience = m_baseRequiredExperience;
  visitor.Field("base_required_experience", baseRequiredExperience);
  SetBaseRequiredExperience(baseRequiredExperience);
  int requiredExperienceGrowth = m_requiredExperienceGrowth;
  visitor.Field("required_experience_growth", requiredExperienceGrowth);
  SetRequiredExperienceGrowth(requiredExperienceGrowth);
}

void zorynth::ExperienceComponent::AddExperience(int amount) {
  if (amount <= 0) {
    return;
  }
  m_experience += amount;
  while (m_experience >= GetRequiredExperience()) {
    m_experience -= GetRequiredExperience();
    m_level++;
  }
}

int zorynth::ExperienceComponent::GetRequiredExperience() const {
  return m_baseRequiredExperience + m_requiredExperienceGrowth * (m_level - 1);
}

float zorynth::ExperienceComponent::GetProgress() const {
  return static_cast<float>(m_experience) /
         static_cast<float>(GetRequiredExperience());
}

void zorynth::ExperienceComponent::SetBaseRequiredExperience(int experience) {
  if (experience <= 0) {
    Fatal("ExperienceComponent::SetBaseRequiredExperience: experience must be "
          "positive");
  }
  m_baseRequiredExperience = experience;
}

void zorynth::ExperienceComponent::SetRequiredExperienceGrowth(int growth) {
  if (growth < 0) {
    Fatal("ExperienceComponent::SetRequiredExperienceGrowth: growth must not "
          "be negative");
  }
  m_requiredExperienceGrowth = growth;
}
