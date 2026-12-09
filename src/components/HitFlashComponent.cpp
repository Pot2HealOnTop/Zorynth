#include "components/HitFlashComponent.h"
#include "components/HealthComponent.h"
#include "components/SpriteComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(HitFlashComponent);

zorynth::HitFlashComponent::HitFlashComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::HitFlashComponent::Initialize(const GameContext &) {
  if (!m_health.IsValid()) {
    Fatal("HitFlashComponent::Initialize: no health to listen to");
  }
  if (!m_sprite.IsValid()) {
    Fatal("HitFlashComponent::Initialize: no sprite to flash");
  }
  m_restColor = m_sprite.Get().GetColor();
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::HitFlashComponent::Update(const GameContext &context) {
  if (!IsFlashing()) {
    return;
  }
  m_remaining -= context.ElapsedTime;
  if (!IsFlashing()) {
    RestoreColor();
  }
}

void zorynth::HitFlashComponent::CleanUp(const GameContext &) {
  if (IsFlashing() && m_sprite.IsValid()) {
    m_sprite.Get().SetColor(m_restColor);
  }
  m_remaining = sf::Time::Zero;
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
}

void zorynth::HitFlashComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<SpriteComponent> sprite = m_sprite;
  visitor.Field("sprite", sprite);
  SetSprite(sprite);
  visitor.Field("color", m_color);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
}

void zorynth::HitFlashComponent::OnDamaged(Handle<HealthComponent>,
                                           const DamageEvent &) {
  if (!m_sprite.IsValid()) {
    return;
  }
  m_sprite.Get().SetColor(m_color);
  m_remaining = m_duration;
}

void zorynth::HitFlashComponent::SetHealth(Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("HitFlashComponent::SetHealth: health owned by another entity");
  }
  m_health = health;
}

void zorynth::HitFlashComponent::SetSprite(Handle<SpriteComponent> sprite) {
  if (sprite.IsValid() && sprite.Get().GetOwner() != GetOwner()) {
    Fatal("HitFlashComponent::SetSprite: sprite owned by another entity");
  }
  m_sprite = sprite;
}

void zorynth::HitFlashComponent::SetDuration(sf::Time duration) {
  if (duration < sf::Time::Zero) {
    Fatal("HitFlashComponent::SetDuration: negative duration");
  }
  m_duration = duration;
}

void zorynth::HitFlashComponent::SetRestColor(sf::Color restColor) {
  m_restColor = restColor;
  if (!IsFlashing()) {
    RestoreColor();
  }
}

void zorynth::HitFlashComponent::RestoreColor() {
  if (m_sprite.IsValid()) {
    m_sprite.Get().SetColor(m_restColor);
  }
}
