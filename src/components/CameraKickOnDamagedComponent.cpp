#include "components/CameraKickOnDamagedComponent.h"
#include "components/HealthComponent.h"
#include "core/CameraManager.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(CameraKickOnDamagedComponent);

zorynth::CameraKickOnDamagedComponent::CameraKickOnDamagedComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::CameraKickOnDamagedComponent::Initialize(
    const GameContext &context) {
  if (!m_health.IsValid()) {
    Fatal("CameraKickOnDamagedComponent::Initialize: no health to listen to");
  }
  m_cameras = &context.Cameras;
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::CameraKickOnDamagedComponent::Update(const GameContext &) {}

void zorynth::CameraKickOnDamagedComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
  m_cameras = nullptr;
}

void zorynth::CameraKickOnDamagedComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  float zoom = m_zoom;
  visitor.Field("zoom", zoom);
  SetZoom(zoom);
  float shake = m_shake;
  visitor.Field("shake", shake);
  SetShake(shake);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
}

void zorynth::CameraKickOnDamagedComponent::OnDamaged(Handle<HealthComponent>,
                                                      const DamageEvent &) {
  if (m_cameras == nullptr) {
    Fatal("CameraKickOnDamagedComponent::OnDamaged: the component is not "
          "initialized");
  }
  m_cameras->Kick(m_zoom, m_shake, m_duration);
}

void zorynth::CameraKickOnDamagedComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("CameraKickOnDamagedComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}

void zorynth::CameraKickOnDamagedComponent::SetZoom(float zoom) {
  if (zoom < 0.f) {
    Fatal("CameraKickOnDamagedComponent::SetZoom: negative zoom");
  }
  m_zoom = zoom;
}

void zorynth::CameraKickOnDamagedComponent::SetShake(float shake) {
  if (shake < 0.f) {
    Fatal("CameraKickOnDamagedComponent::SetShake: negative shake");
  }
  m_shake = shake;
}

void zorynth::CameraKickOnDamagedComponent::SetDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("CameraKickOnDamagedComponent::SetDuration: duration must be "
          "positive");
  }
  m_duration = duration;
}
