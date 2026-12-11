#include "debug/DebugSkipWavesComponent.h"
#include "components/WaveSpawnerComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/InputManager.h"

REGISTER_COMPONENT(DebugSkipWavesComponent);

zorynth::DebugSkipWavesComponent::DebugSkipWavesComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DebugSkipWavesComponent::Initialize(const GameContext &) {}

void zorynth::DebugSkipWavesComponent::Update(const GameContext &context) {
  if (m_spawner.IsValid() &&
      context.Input.GetDebugActionMap().SkipToBoss.IsPressedThisFrame()) {
    m_spawner.Get().SkipToLastWave();
  }
}

void zorynth::DebugSkipWavesComponent::CleanUp(const GameContext &) {}

void zorynth::DebugSkipWavesComponent::Describe(FieldVisitor &visitor) {
  Handle<WaveSpawnerComponent> spawner = m_spawner;
  visitor.Field("spawner", spawner);
  SetSpawner(spawner);
}

void zorynth::DebugSkipWavesComponent::SetSpawner(
    Handle<WaveSpawnerComponent> spawner) {
  if (spawner.IsValid() && spawner.Get().GetOwner() != GetOwner()) {
    Fatal("DebugSkipWavesComponent::SetSpawner: spawner owned by another "
          "entity");
  }
  m_spawner = spawner;
}
