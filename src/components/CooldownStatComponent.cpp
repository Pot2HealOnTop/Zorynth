#include "components/CooldownStatComponent.h"
#include "components/AttackComponent.h"
#include "components/StatsComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(CooldownStatComponent);

zorynth::CooldownStatComponent::CooldownStatComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::CooldownStatComponent::Initialize(const GameContext &) {
  if (!m_attack.IsValid()) {
    Fatal("CooldownStatComponent::Initialize: no attack to drive");
  }
  m_base = m_attack.Get().GetCooldown();
  m_watcher.Reset();
}

void zorynth::CooldownStatComponent::Update(const GameContext &) {
  const StatsComponent *stats = m_watcher.FindChange(GetOwner().Get());
  if (stats == nullptr || !m_attack.IsValid()) {
    return;
  }
  const float seconds = stats->Apply(Stat::Cooldown, m_base.asSeconds());
  m_attack.Get().SetCooldown(sf::seconds(seconds > 0.f ? seconds : 0.f));
}

void zorynth::CooldownStatComponent::CleanUp(const GameContext &) {
  m_watcher.Reset();
}

void zorynth::CooldownStatComponent::Describe(FieldVisitor &visitor) {
  Handle<AttackComponent> attack = m_attack;
  visitor.Field("attack", attack);
  SetAttack(attack);
}

void zorynth::CooldownStatComponent::SetAttack(Handle<AttackComponent> attack) {
  if (attack.IsValid() && attack.Get().GetOwner() != GetOwner()) {
    Fatal("CooldownStatComponent::SetAttack: attack owned by another entity");
  }
  m_attack = attack;
}
