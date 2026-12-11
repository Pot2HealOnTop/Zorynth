#include "components/PlaySoundOnAttackComponent.h"
#include "audio/SoundManager.h"
#include "components/AttackComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(PlaySoundOnAttackComponent);

zorynth::PlaySoundOnAttackComponent::PlaySoundOnAttackComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::PlaySoundOnAttackComponent::Initialize(const GameContext &) {
  if (!m_attack.IsValid() || !m_sound.IsValid()) {
    Fatal("PlaySoundOnAttackComponent::Initialize: needs an attack and a "
          "sound");
  }
  m_playedCount = m_attack.Get().GetStartedCount();
}

void zorynth::PlaySoundOnAttackComponent::Update(const GameContext &context) {
  const int startedCount = m_attack.Get().GetStartedCount();
  if (startedCount != m_playedCount) {
    m_playedCount = startedCount;
    context.Sounds.Play(m_sound);
  }
}

void zorynth::PlaySoundOnAttackComponent::CleanUp(const GameContext &) {}

void zorynth::PlaySoundOnAttackComponent::Describe(FieldVisitor &visitor) {
  Handle<AttackComponent> attack = m_attack;
  visitor.Field("attack", attack);
  SetAttack(attack);
  visitor.Field("sound", m_sound);
}

void zorynth::PlaySoundOnAttackComponent::SetAttack(
    Handle<AttackComponent> attack) {
  m_attack = attack;
}
