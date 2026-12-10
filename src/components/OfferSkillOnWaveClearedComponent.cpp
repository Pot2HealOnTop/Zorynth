#include "components/OfferSkillOnWaveClearedComponent.h"
#include "components/SkillChoiceComponent.h"
#include "components/WaveSpawnerComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(OfferSkillOnWaveClearedComponent);

zorynth::OfferSkillOnWaveClearedComponent::OfferSkillOnWaveClearedComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::OfferSkillOnWaveClearedComponent::Initialize(
    const GameContext &) {
  if (!m_spawner.IsValid()) {
    Fatal("OfferSkillOnWaveClearedComponent::Initialize: no spawner to "
          "listen to");
  }
  if (!m_choice.IsValid()) {
    Fatal("OfferSkillOnWaveClearedComponent::Initialize: no skill choice to "
          "offer from");
  }
  m_spawner.Get().Subscribe(HandleOf(*this));
}

void zorynth::OfferSkillOnWaveClearedComponent::Update(const GameContext &) {}

void zorynth::OfferSkillOnWaveClearedComponent::CleanUp(const GameContext &) {
  if (m_spawner.IsValid()) {
    m_spawner.Get().Unsubscribe(HandleOf(*this));
  }
}

void zorynth::OfferSkillOnWaveClearedComponent::Describe(
    FieldVisitor &visitor) {
  Handle<WaveSpawnerComponent> spawner = m_spawner;
  visitor.Field("spawner", spawner);
  SetSpawner(spawner);
  visitor.Field("choice", m_choice);
}

void zorynth::OfferSkillOnWaveClearedComponent::OnWaveCleared(
    Handle<WaveSpawnerComponent> spawner, int waveIndex) {
  const bool isLastWave = waveIndex + 1 >= spawner.Get().GetWaveCount();
  if (!isLastWave && m_choice.IsValid()) {
    m_choice.Get().RequestOffer();
  }
}

void zorynth::OfferSkillOnWaveClearedComponent::SetSpawner(
    Handle<WaveSpawnerComponent> spawner) {
  if (spawner.IsValid() && spawner.Get().GetOwner() != GetOwner()) {
    Fatal("OfferSkillOnWaveClearedComponent::SetSpawner: spawner owned by "
          "another entity");
  }
  m_spawner = spawner;
}
