#include "components/SlowMotionWhileSlashingComponent.h"
#include "components/AttackComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/TimeScaler.h"

REGISTER_COMPONENT(SlowMotionWhileSlashingComponent);

zorynth::SlowMotionWhileSlashingComponent::SlowMotionWhileSlashingComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SlowMotionWhileSlashingComponent::Initialize(
    const GameContext &context) {
  if (!m_slash.IsValid()) {
    Fatal("SlowMotionWhileSlashingComponent::Initialize: no slash to watch");
  }
  m_time = &context.Time;
  m_wasSlashing = false;
}

void zorynth::SlowMotionWhileSlashingComponent::Update(const GameContext &) {
  if (!m_slash.IsValid() || m_time == nullptr) {
    return;
  }
  const AttackComponent &slash = m_slash.Get();
  const bool hasStartedSlashing = slash.IsAttacking() && !m_wasSlashing;
  m_wasSlashing = slash.IsAttacking();
  if (hasStartedSlashing) {
    m_time->RequestSlowMotion(m_scale, slash.GetDuration() / m_scale);
  }
}

void zorynth::SlowMotionWhileSlashingComponent::CleanUp(const GameContext &) {
  m_time = nullptr;
}

void zorynth::SlowMotionWhileSlashingComponent::Describe(
    FieldVisitor &visitor) {
  Handle<AttackComponent> slash = m_slash;
  visitor.Field("slash", slash);
  SetSlash(slash);
  float scale = m_scale;
  visitor.Field("scale", scale);
  SetScale(scale);
}

void zorynth::SlowMotionWhileSlashingComponent::SetSlash(
    Handle<AttackComponent> slash) {
  if (slash.IsValid() && slash.Get().GetOwner() != GetOwner()) {
    Fatal("SlowMotionWhileSlashingComponent::SetSlash: slash owned by another "
          "entity");
  }
  m_slash = slash;
}

void zorynth::SlowMotionWhileSlashingComponent::SetScale(float scale) {
  if (scale <= 0.f || scale > 1.f) {
    Fatal("SlowMotionWhileSlashingComponent::SetScale: scale must be in ]0, "
          "1]");
  }
  m_scale = scale;
}
