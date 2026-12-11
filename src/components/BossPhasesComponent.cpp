#include "components/BossPhasesComponent.h"
#include "components/HealthComponent.h"
#include "components/TargetAssignment.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/World.h"

REGISTER_COMPONENT(BossPhasesComponent);

void zorynth::BossPhase::Describe(FieldVisitor &visitor) {
  visitor.Field("entity", PhaseEntity);
  visitor.Field("until_health_ratio", UntilHealthRatio);
}

zorynth::BossPhasesComponent::BossPhasesComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::BossPhasesComponent::Initialize(const GameContext &) {
  if (!m_health.IsValid() || !m_parent.IsValid() || m_phaseCount == 0) {
    Fatal("BossPhasesComponent::Initialize: needs a health, a parent and at "
          "least one phase");
  }
  if (!HasDecreasingRatios()) {
    Fatal("BossPhasesComponent::Initialize: phase health ratios must "
          "decrease, between 0 and 1");
  }
  m_health.Get().Subscribe(HandleOf(*this));
  StartPhase(0);
}

void zorynth::BossPhasesComponent::Update(const GameContext &) {
  if (m_isPhaseOver) {
    StartPhase(m_phaseIndex + 1);
  }
}

void zorynth::BossPhasesComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
  EndPhaseEntity();
  m_phaseIndex = NoPhase;
  m_isPhaseOver = false;
}

void zorynth::BossPhasesComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<Transform> parent = m_parent;
  visitor.Field("parent", parent);
  SetParent(parent);
  visitor.Field("phases", m_phases, m_phaseCount);
  Handle<const Transform> target = m_target;
  visitor.Field("target", target);
  SetTarget(target);
}

void zorynth::BossPhasesComponent::OnDamaged(Handle<HealthComponent> health,
                                             const DamageEvent &) {
  if (m_phaseIndex == NoPhase || IsLastPhase() || !health.IsValid()) {
    return;
  }
  const HealthComponent &bossHealth = health.Get();
  if (bossHealth.GetHealth() <= bossHealth.GetMinHealth()) {
    m_isPhaseOver = true;
  }
}

void zorynth::BossPhasesComponent::SetHealth(Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("BossPhasesComponent::SetHealth: health owned by another entity");
  }
  m_health = health;
}

void zorynth::BossPhasesComponent::SetParent(Handle<Transform> parent) {
  if (parent.IsValid() && parent.Get().GetOwner() != GetOwner()) {
    Fatal("BossPhasesComponent::SetParent: parent owned by another entity");
  }
  m_parent = parent;
}

void zorynth::BossPhasesComponent::SetTarget(Handle<const Transform> target) {
  m_target = target;
  if (m_phaseEntity.IsValid()) {
    AssignTarget(m_phaseEntity.Get(), m_target);
  }
}

bool zorynth::BossPhasesComponent::HasDecreasingRatios() const {
  for (int index = 0; index < m_phaseCount; index++) {
    const float ratio = m_phases[index].UntilHealthRatio;
    if (ratio < 0.f || ratio >= 1.f) {
      return false;
    }
    if (index > 0 && ratio >= m_phases[index - 1].UntilHealthRatio) {
      return false;
    }
  }
  return true;
}

void zorynth::BossPhasesComponent::StartPhase(int index) {
  EndPhaseEntity();
  m_isPhaseOver = false;
  m_phaseIndex = index;
  const BossPhase &phase = m_phases[index];
  HealthComponent &health = m_health.Get();
  health.SetMinHealth(
      IsLastPhase() ? 0.f : health.GetMaxHealth() * phase.UntilHealthRatio);
  if (!phase.PhaseEntity.IsValid()) {
    return;
  }
  m_phaseEntity = GetOwner().Get().GetWorld().Spawn(phase.PhaseEntity);
  const Handle<Transform> transform =
      m_phaseEntity.Get().GetComponent<Transform>();
  if (!transform.IsValid()) {
    Fatal("BossPhasesComponent::StartPhase: the phase entity has no "
          "transform");
  }
  transform.Get().SetParent(m_parent, false);
  AssignTarget(m_phaseEntity.Get(), m_target);
}

void zorynth::BossPhasesComponent::EndPhaseEntity() {
  if (m_phaseEntity.IsValid()) {
    m_phaseEntity.Get().Destroy();
  }
  m_phaseEntity.Reset();
}
