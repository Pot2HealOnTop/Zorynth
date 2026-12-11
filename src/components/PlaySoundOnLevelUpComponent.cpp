#include "components/PlaySoundOnLevelUpComponent.h"
#include "audio/SoundManager.h"
#include "components/ExperienceComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(PlaySoundOnLevelUpComponent);

zorynth::PlaySoundOnLevelUpComponent::PlaySoundOnLevelUpComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::PlaySoundOnLevelUpComponent::Initialize(
    const GameContext &context) {
  if (!m_experience.IsValid() || !m_sound.IsValid()) {
    Fatal("PlaySoundOnLevelUpComponent::Initialize: needs an experience and "
          "a sound");
  }
  m_sounds = &context.Sounds;
  m_experience.Get().Subscribe(HandleOf(*this));
}

void zorynth::PlaySoundOnLevelUpComponent::Update(const GameContext &) {}

void zorynth::PlaySoundOnLevelUpComponent::CleanUp(const GameContext &) {
  if (m_experience.IsValid()) {
    m_experience.Get().Unsubscribe(HandleOf(*this));
  }
  m_sounds = nullptr;
}

void zorynth::PlaySoundOnLevelUpComponent::Describe(FieldVisitor &visitor) {
  Handle<ExperienceComponent> experience = m_experience;
  visitor.Field("experience", experience);
  SetExperience(experience);
  visitor.Field("sound", m_sound);
}

void zorynth::PlaySoundOnLevelUpComponent::OnLevelUp(
    Handle<ExperienceComponent>, int) {
  if (m_sounds != nullptr) {
    m_sounds->Play(m_sound);
  }
}

void zorynth::PlaySoundOnLevelUpComponent::SetExperience(
    Handle<ExperienceComponent> experience) {
  if (experience.IsValid() && experience.Get().GetOwner() != GetOwner()) {
    Fatal("PlaySoundOnLevelUpComponent::SetExperience: experience owned by "
          "another entity");
  }
  m_experience = experience;
}
