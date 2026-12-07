#include "components/SlowMotionOnDamagedComponent.h"
#include "components/HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/TimeScaler.h"

REGISTER_COMPONENT(SlowMotionOnDamagedComponent);

zorynth::SlowMotionOnDamagedComponent::SlowMotionOnDamagedComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SlowMotionOnDamagedComponent::Initialize(
    const GameContext &context) {
  if (!m_health.IsValid()) {
    Fatal("SlowMotionOnDamagedComponent::Initialize: no health to listen to");
  }
  m_time = &context.Time;
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::SlowMotionOnDamagedComponent::Update(const GameContext &) {}

void zorynth::SlowMotionOnDamagedComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
  m_time = nullptr;
}

void zorynth::SlowMotionOnDamagedComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  float scale = m_scale;
  visitor.Field("scale", scale);
  SetScale(scale);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
}

void zorynth::SlowMotionOnDamagedComponent::OnDamaged(Handle<HealthComponent>,
                                                      const DamageEvent &) {
  if (m_time == nullptr) {
    Fatal("SlowMotionOnDamagedComponent::OnDamaged: the component is not "
          "initialized");
  }
  m_time->RequestSlowMotion(m_scale, m_duration);
}

void zorynth::SlowMotionOnDamagedComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("SlowMotionOnDamagedComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}

void zorynth::SlowMotionOnDamagedComponent::SetScale(float scale) {
  if (scale < 0.f || scale > 1.f) {
    Fatal("SlowMotionOnDamagedComponent::SetScale: scale must be in [0, 1]");
  }
  m_scale = scale;
}

void zorynth::SlowMotionOnDamagedComponent::SetDuration(sf::Time duration) {
  if (duration < sf::Time::Zero) {
    Fatal("SlowMotionOnDamagedComponent::SetDuration: negative duration");
  }
  m_duration = duration;
}
