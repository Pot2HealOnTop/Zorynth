#include "components/LaunchSlashWaveOnAttackComponent.h"
#include "components/AttackComponent.h"
#include "components/SlashWaveComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/World.h"

REGISTER_COMPONENT(LaunchSlashWaveOnAttackComponent);

zorynth::LaunchSlashWaveOnAttackComponent::LaunchSlashWaveOnAttackComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::LaunchSlashWaveOnAttackComponent::Initialize(
    const GameContext &) {
  if (!m_attack.IsValid() || !m_transform.IsValid()) {
    Fatal("LaunchSlashWaveOnAttackComponent::Initialize: needs an attack and "
          "a transform");
  }
  if (!m_wave.IsValid()) {
    Fatal("LaunchSlashWaveOnAttackComponent::Initialize: no wave entity");
  }
  m_wasAttacking = false;
}

void zorynth::LaunchSlashWaveOnAttackComponent::Update(const GameContext &) {
  const bool isAttacking = m_attack.Get().IsAttacking();
  const bool hasStartedAttacking = isAttacking && !m_wasAttacking;
  m_wasAttacking = isAttacking;
  if (hasStartedAttacking) {
    Launch();
  }
}

void zorynth::LaunchSlashWaveOnAttackComponent::CleanUp(const GameContext &) {
  m_wasAttacking = false;
}

void zorynth::LaunchSlashWaveOnAttackComponent::Describe(
    FieldVisitor &visitor) {
  Handle<AttackComponent> attack = m_attack;
  visitor.Field("attack", attack);
  SetAttack(attack);
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("wave", m_wave);
}

void zorynth::LaunchSlashWaveOnAttackComponent::SetAttack(
    Handle<AttackComponent> attack) {
  if (attack.IsValid() && attack.Get().GetOwner() != GetOwner()) {
    Fatal("LaunchSlashWaveOnAttackComponent::SetAttack: attack owned by "
          "another entity");
  }
  m_attack = attack;
}

void zorynth::LaunchSlashWaveOnAttackComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("LaunchSlashWaveOnAttackComponent::SetTransform: transform owned "
          "by another entity");
  }
  m_transform = transform;
}

void zorynth::LaunchSlashWaveOnAttackComponent::Launch() {
  const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(m_wave);
  const Handle<SlashWaveComponent> wave =
      spawned.Get().GetComponent<SlashWaveComponent>();
  if (!wave.IsValid()) {
    Fatal("LaunchSlashWaveOnAttackComponent::Launch: the wave entity needs a "
          "slash wave");
  }
  const AttackComponent &attack = m_attack.Get();
  const sf::Angle aim = attack.GetStartAngle() + attack.GetSweptArc() / 2.f;
  wave.Get().Launch(GetWielder().GetPosition(), aim);
}

zorynth::Transform &zorynth::LaunchSlashWaveOnAttackComponent::GetWielder() {
  const Handle<Transform> parent = m_transform.Get().GetParent();
  return parent.IsValid() ? parent.Get() : m_transform.Get();
}
