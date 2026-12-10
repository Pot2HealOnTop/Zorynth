#include "components/UpgradeDropManagerComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"

REGISTER_COMPONENT(UpgradeDropManagerComponent);

zorynth::UpgradeDropManagerComponent::UpgradeDropManagerComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::UpgradeDropManagerComponent::Initialize(const GameContext &) {
  if (!m_drop.IsValid()) {
    Fatal("UpgradeDropManagerComponent::Initialize: no drop entity");
  }
  m_killsSinceDrop = 0;
}

void zorynth::UpgradeDropManagerComponent::Update(const GameContext &) {}

void zorynth::UpgradeDropManagerComponent::CleanUp(const GameContext &) {
  m_killsSinceDrop = 0;
}

void zorynth::UpgradeDropManagerComponent::Describe(FieldVisitor &visitor) {
  visitor.Field("drop", m_drop);
}

void zorynth::UpgradeDropManagerComponent::RegisterEnemyKill(
    sf::Vector2f position) {
  m_killsSinceDrop++;
  bool shouldDrop = m_killsSinceDrop >= GuaranteedDropKills;
  if (!shouldDrop && m_killsSinceDrop % KillRollInterval == 0) {
    const int roll = GetOwner().Get().GetWorld().GetRandom().NextInt(
        1, DropChanceDenominator);
    shouldDrop = roll == 1;
  }
  if (!shouldDrop) {
    return;
  }
  SpawnDrop(position);
  m_killsSinceDrop = 0;
}

void zorynth::UpgradeDropManagerComponent::SpawnDrop(sf::Vector2f position) {
  const Handle<Entity> drop = GetOwner().Get().GetWorld().Spawn(m_drop);
  if (!drop.IsValid()) {
    Fatal("UpgradeDropManagerComponent::SpawnDrop: failed to spawn drop");
  }
  const Handle<Transform> transform = drop.Get().GetComponent<Transform>();
  if (!transform.IsValid()) {
    Fatal("UpgradeDropManagerComponent::SpawnDrop: drop entity needs a "
          "transform");
  }
  transform.Get().SetPosition(position);
}
