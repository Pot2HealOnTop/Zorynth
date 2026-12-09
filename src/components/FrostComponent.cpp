#include "components/FrostComponent.h"
#include "components/HitFlashComponent.h"
#include "components/SpriteComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/Stat.h"

REGISTER_COMPONENT(FrostComponent);

zorynth::FrostComponent::FrostComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::FrostComponent::Initialize(const GameContext &) {}

void zorynth::FrostComponent::Update(const GameContext &context) {
  if (!IsActive()) {
    return;
  }
  m_remaining -= context.ElapsedTime;
  if (!IsActive()) {
    Stop();
    GetOwner().Get().RemoveComponent(HandleOf(*this));
  }
}

void zorynth::FrostComponent::CleanUp(const GameContext &) {
  if (IsActive()) {
    Stop();
  }
  m_remaining = sf::Time::Zero;
}

void zorynth::FrostComponent::Describe(FieldVisitor &visitor) {
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
  float speedMultiplier = m_speedMultiplier;
  visitor.Field("speed_multiplier", speedMultiplier);
  SetSpeedMultiplier(speedMultiplier);
  visitor.Field("tint", m_tint);
}

void zorynth::FrostComponent::Start() {
  if (!IsActive()) {
    SlowDown();
    Tint();
  }
  m_remaining = m_duration;
}

void zorynth::FrostComponent::SetDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("FrostComponent::SetDuration: duration must be positive");
  }
  m_duration = duration;
}

void zorynth::FrostComponent::SetSpeedMultiplier(float speedMultiplier) {
  if (speedMultiplier < 0.f) {
    Fatal("FrostComponent::SetSpeedMultiplier: negative multiplier");
  }
  m_speedMultiplier = speedMultiplier;
}

void zorynth::FrostComponent::SlowDown() {
  m_stats = StatsComponent::FindAbove(GetOwner().Get());
  if (m_stats.IsValid()) {
    m_modifier = m_stats.Get().AddModifier(Stat::Speed, 0.f, m_speedMultiplier);
  }
}

void zorynth::FrostComponent::Tint() {
  Entity &owner = GetOwner().Get();
  m_sprite = owner.GetComponent<SpriteComponent>();
  m_hitFlash = owner.GetComponent<HitFlashComponent>();
  m_previousColor = FindRestColor();
  SetRestColor(m_tint);
}

void zorynth::FrostComponent::Stop() {
  if (m_stats.IsValid() && m_modifier != StatsComponent::NoModifier) {
    m_stats.Get().RemoveModifier(m_modifier);
  }
  m_modifier = StatsComponent::NoModifier;
  SetRestColor(m_previousColor);
}

void zorynth::FrostComponent::SetRestColor(sf::Color color) {
  if (m_hitFlash.IsValid()) {
    m_hitFlash.Get().SetRestColor(color);
  } else if (m_sprite.IsValid()) {
    m_sprite.Get().SetColor(color);
  }
}

sf::Color zorynth::FrostComponent::FindRestColor() const {
  if (m_hitFlash.IsValid()) {
    return m_hitFlash.Get().GetRestColor();
  }
  return m_sprite.IsValid() ? m_sprite.Get().GetColor() : sf::Color::White;
}
