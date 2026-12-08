#include "components/CameraShakeOnSlashComponent.h"
#include "components/AttackComponent.h"
#include "core/CameraManager.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(CameraShakeOnSlashComponent);

zorynth::CameraShakeOnSlashComponent::CameraShakeOnSlashComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::CameraShakeOnSlashComponent::Initialize(
    const GameContext &context) {
  if (!m_slash.IsValid()) {
    Fatal("CameraShakeOnSlashComponent::Initialize: no slash to watch");
  }
  if (!m_shake.IsValid()) {
    Fatal("CameraShakeOnSlashComponent::Initialize: no camera shake");
  }
  m_cameras = &context.Cameras;
  m_wasSlashing = false;
}

void zorynth::CameraShakeOnSlashComponent::Update(const GameContext &) {
  if (!m_slash.IsValid() || m_cameras == nullptr) {
    return;
  }
  const bool isSlashing = m_slash.Get().IsAttacking();
  const bool hasStartedSlashing = isSlashing && !m_wasSlashing;
  m_wasSlashing = isSlashing;
  if (hasStartedSlashing) {
    m_cameras->Shake(m_shake->GetValue());
  }
}

void zorynth::CameraShakeOnSlashComponent::CleanUp(const GameContext &) {
  m_cameras = nullptr;
}

void zorynth::CameraShakeOnSlashComponent::Describe(FieldVisitor &visitor) {
  Handle<AttackComponent> slash = m_slash;
  visitor.Field("slash", slash);
  SetSlash(slash);
  visitor.Field("shake", m_shake);
}

void zorynth::CameraShakeOnSlashComponent::SetSlash(
    Handle<AttackComponent> slash) {
  if (slash.IsValid() && slash.Get().GetOwner() != GetOwner()) {
    Fatal("CameraShakeOnSlashComponent::SetSlash: slash owned by another "
          "entity");
  }
  m_slash = slash;
}
