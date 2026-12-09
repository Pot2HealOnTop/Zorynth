#include "components/SlowMotionOnComboComponent.h"
#include "components/AttackComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/TimeScaler.h"

REGISTER_COMPONENT(SlowMotionOnComboComponent);

void zorynth::SlowMotionTier::Describe(FieldVisitor &visitor) {
  visitor.Field("min_hits", MinHits);
  visitor.Field("scale", Scale);
  visitor.Field("duration", Duration);
  if (MinHits <= 0) {
    Fatal("SlowMotionTier::Describe: min_hits must be positive");
  }
  if (Scale <= 0.f || Scale > 1.f) {
    Fatal("SlowMotionTier::Describe: scale must be in ]0, 1]");
  }
  if (Duration <= sf::Time::Zero) {
    Fatal("SlowMotionTier::Describe: duration must be positive");
  }
}

zorynth::SlowMotionOnComboComponent::SlowMotionOnComboComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SlowMotionOnComboComponent::Initialize(
    const GameContext &context) {
  if (!m_attack.IsValid()) {
    Fatal("SlowMotionOnComboComponent::Initialize: no attack to watch");
  }
  m_time = &context.Time;
  m_wasAttacking = false;
}

void zorynth::SlowMotionOnComboComponent::Update(const GameContext &) {
  if (!m_attack.IsValid() || m_time == nullptr) {
    return;
  }
  const AttackComponent &attack = m_attack.Get();
  const bool hasFinishedAttacking = m_wasAttacking && !attack.IsAttacking();
  m_wasAttacking = attack.IsAttacking();
  if (!hasFinishedAttacking) {
    return;
  }
  const SlowMotionTier *tier = FindTier(attack.GetLastHitCount());
  if (tier != nullptr) {
    m_time->RequestSlowMotion(tier->Scale, tier->Duration);
  }
}

void zorynth::SlowMotionOnComboComponent::CleanUp(const GameContext &) {
  m_time = nullptr;
}

void zorynth::SlowMotionOnComboComponent::Describe(FieldVisitor &visitor) {
  Handle<AttackComponent> attack = m_attack;
  visitor.Field("attack", attack);
  SetAttack(attack);
  visitor.Field("tiers", m_tiers, m_tierCount);
}

void zorynth::SlowMotionOnComboComponent::SetAttack(
    Handle<AttackComponent> attack) {
  if (attack.IsValid() && attack.Get().GetOwner() != GetOwner()) {
    Fatal("SlowMotionOnComboComponent::SetAttack: attack owned by another "
          "entity");
  }
  m_attack = attack;
}

const zorynth::SlowMotionTier *
zorynth::SlowMotionOnComboComponent::FindTier(int hitCount) const {
  const SlowMotionTier *strongest = nullptr;
  for (int index = 0; index < m_tierCount; index++) {
    const SlowMotionTier &tier = m_tiers[index];
    const bool isReached = hitCount >= tier.MinHits;
    if (isReached &&
        (strongest == nullptr || tier.MinHits > strongest->MinHits)) {
      strongest = &tier;
    }
  }
  return strongest;
}
