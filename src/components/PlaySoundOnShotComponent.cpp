#include "components/PlaySoundOnShotComponent.h"
#include "audio/SoundManager.h"
#include "components/ShootWhileStoppedComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(PlaySoundOnShotComponent);

zorynth::PlaySoundOnShotComponent::PlaySoundOnShotComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::PlaySoundOnShotComponent::Initialize(const GameContext &) {
  if (!m_shooter.IsValid() || !m_sound.IsValid()) {
    Fatal("PlaySoundOnShotComponent::Initialize: needs a shooter and a "
          "sound");
  }
  m_playedCount = m_shooter.Get().GetLaunchedCount();
}

void zorynth::PlaySoundOnShotComponent::Update(const GameContext &context) {
  const int launchedCount = m_shooter.Get().GetLaunchedCount();
  if (launchedCount != m_playedCount) {
    m_playedCount = launchedCount;
    context.Sounds.Play(m_sound);
  }
}

void zorynth::PlaySoundOnShotComponent::CleanUp(const GameContext &) {}

void zorynth::PlaySoundOnShotComponent::Describe(FieldVisitor &visitor) {
  Handle<ShootWhileStoppedComponent> shooter = m_shooter;
  visitor.Field("shooter", shooter);
  SetShooter(shooter);
  visitor.Field("sound", m_sound);
}

void zorynth::PlaySoundOnShotComponent::SetShooter(
    Handle<ShootWhileStoppedComponent> shooter) {
  m_shooter = shooter;
}
