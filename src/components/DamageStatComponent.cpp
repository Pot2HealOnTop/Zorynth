#include "components/DamageStatComponent.h"
#include "abilities/Damage.h"
#include "components/AttackComponent.h"
#include "components/StatsComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(DamageStatComponent);

zorynth::DamageStatComponent::DamageStatComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DamageStatComponent::Initialize(const GameContext &) {
  if (!m_slash.IsValid() || m_slash.Get().GetDamage() == nullptr) {
    Fatal("DamageStatComponent::Initialize: no slash damage to drive");
  }
  m_base = m_slash.Get().GetDamage()->GetAmount();
  const Damage *finisher = m_slash.Get().GetFinisherDamage();
  m_finisherBase = finisher != nullptr ? finisher->GetAmount() : 0.f;
  m_watcher.Reset();
}

void zorynth::DamageStatComponent::Update(const GameContext &) {
  const StatsComponent *stats = m_watcher.FindChange(GetOwner().Get());
  if (stats == nullptr || !m_slash.IsValid()) {
    return;
  }
  Damage *damage = m_slash.Get().GetDamage();
  if (damage != nullptr) {
    damage->SetAmount(stats->Apply(Stat::Damage, m_base));
  }
  Damage *finisher = m_slash.Get().GetFinisherDamage();
  if (finisher != nullptr) {
    finisher->SetAmount(stats->Apply(Stat::Damage, m_finisherBase));
  }
}

void zorynth::DamageStatComponent::CleanUp(const GameContext &) {
  m_watcher.Reset();
}

void zorynth::DamageStatComponent::Describe(FieldVisitor &visitor) {
  Handle<AttackComponent> slash = m_slash;
  visitor.Field("slash", slash);
  SetSlash(slash);
}

void zorynth::DamageStatComponent::SetSlash(Handle<AttackComponent> slash) {
  if (slash.IsValid() && slash.Get().GetOwner() != GetOwner()) {
    Fatal("DamageStatComponent::SetSlash: slash owned by another entity");
  }
  m_slash = slash;
}
