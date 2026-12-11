#include "components/PlaySoundOnHealthComponent.h"
#include "audio/SoundManager.h"
#include "components/HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(PlaySoundOnHealthComponent);

zorynth::PlaySoundOnHealthComponent::PlaySoundOnHealthComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::PlaySoundOnHealthComponent::Initialize(
    const GameContext &context) {
  if (!m_health.IsValid()) {
    Fatal("PlaySoundOnHealthComponent::Initialize: no health to listen to");
  }
  if (!m_damagedSound.IsValid() && !m_deathSound.IsValid()) {
    Fatal("PlaySoundOnHealthComponent::Initialize: no sound to play");
  }
  m_sounds = &context.Sounds;
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::PlaySoundOnHealthComponent::Update(const GameContext &) {}

void zorynth::PlaySoundOnHealthComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
  m_sounds = nullptr;
}

void zorynth::PlaySoundOnHealthComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  visitor.Field("damaged_sound", m_damagedSound);
  visitor.Field("death_sound", m_deathSound);
}

void zorynth::PlaySoundOnHealthComponent::OnDamaged(Handle<HealthComponent>,
                                                    const DamageEvent &) {
  Play(m_damagedSound);
}

void zorynth::PlaySoundOnHealthComponent::OnDeath(Handle<HealthComponent>) {
  Play(m_deathSound);
}

void zorynth::PlaySoundOnHealthComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("PlaySoundOnHealthComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}

void zorynth::PlaySoundOnHealthComponent::Play(
    const AssetHandle<SoundAsset> &sound) {
  if (m_sounds != nullptr && sound.IsValid()) {
    m_sounds->Play(sound);
  }
}
