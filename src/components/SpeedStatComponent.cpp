#include "components/SpeedStatComponent.h"
#include "components/MovementComponent.h"
#include "components/StatsComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(SpeedStatComponent);

zorynth::SpeedStatComponent::SpeedStatComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SpeedStatComponent::Initialize(const GameContext &) {
  if (!m_movement.IsValid()) {
    Fatal("SpeedStatComponent::Initialize: no movement to drive");
  }
  m_base = m_movement.Get().GetMaxSpeed();
  m_watcher.Reset();
}

void zorynth::SpeedStatComponent::Update(const GameContext &) {
  const StatsComponent *stats = m_watcher.FindChange(GetOwner().Get());
  if (stats == nullptr || !m_movement.IsValid()) {
    return;
  }
  m_movement.Get().SetMaxSpeed(stats->Apply(Stat::Speed, m_base));
}

void zorynth::SpeedStatComponent::CleanUp(const GameContext &) {
  m_watcher.Reset();
}

void zorynth::SpeedStatComponent::Describe(FieldVisitor &visitor) {
  Handle<MovementComponent> movement = m_movement;
  visitor.Field("movement", movement);
  SetMovement(movement);
}

void zorynth::SpeedStatComponent::SetMovement(
    Handle<MovementComponent> movement) {
  if (movement.IsValid() && movement.Get().GetOwner() != GetOwner()) {
    Fatal("SpeedStatComponent::SetMovement: movement owned by another entity");
  }
  m_movement = movement;
}
