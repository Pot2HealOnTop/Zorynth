#include "components/PlayMusicComponent.h"
#include "audio/MusicManager.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(PlayMusicComponent);

zorynth::PlayMusicComponent::PlayMusicComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::PlayMusicComponent::Initialize(const GameContext &context) {
  if (!m_music.IsValid()) {
    Fatal("PlayMusicComponent::Initialize: no music to play");
  }
  context.Music.CrossFadeTo(m_music, m_fade);
}

void zorynth::PlayMusicComponent::Update(const GameContext &) {}

void zorynth::PlayMusicComponent::CleanUp(const GameContext &) {}

void zorynth::PlayMusicComponent::Describe(FieldVisitor &visitor) {
  visitor.Field("music", m_music);
  sf::Time fade = m_fade;
  visitor.Field("fade", fade);
  SetFade(fade);
}

void zorynth::PlayMusicComponent::SetFade(sf::Time fade) {
  if (fade < sf::Time::Zero) {
    Fatal("PlayMusicComponent::SetFade: negative fade");
  }
  m_fade = fade;
}
