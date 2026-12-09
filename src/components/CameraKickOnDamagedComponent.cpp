#include "components/CameraKickOnDamagedComponent.h"
#include "abilities/DamageOverTime.h"
#include "components/HealthComponent.h"
#include "core/CameraManager.h"
#include "core/ComponentType.h"
#include "core/DamageEvent.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(CameraKickOnDamagedComponent);

namespace {
bool IsDamageOverTime(const zorynth::DamageEvent &event) {
  return dynamic_cast<const zorynth::DamageOverTime *>(event.Source) != nullptr;
}
} // namespace

zorynth::CameraKickOnDamagedComponent::CameraKickOnDamagedComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::CameraKickOnDamagedComponent::Initialize(
    const GameContext &context) {
  if (!m_health.IsValid()) {
    Fatal("CameraKickOnDamagedComponent::Initialize: no health to listen to");
  }
  if (!m_shake.IsValid()) {
    Fatal("CameraKickOnDamagedComponent::Initialize: no camera shake");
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
  visitor.Field("shake", m_shake);
  visitor.Field("ignore_damage_over_time", m_isIgnoringDamageOverTime);
}

void zorynth::CameraKickOnDamagedComponent::OnDamaged(
    Handle<HealthComponent>, const DamageEvent &event) {
  if (m_cameras == nullptr) {
    Fatal("CameraKickOnDamagedComponent::OnDamaged: the component is not "
          "initialized");
  }
  if (m_isIgnoringDamageOverTime && IsDamageOverTime(event)) {
    return;
  }
  m_cameras->Shake(m_shake->GetValue());
}

void zorynth::CameraKickOnDamagedComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("CameraKickOnDamagedComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}
