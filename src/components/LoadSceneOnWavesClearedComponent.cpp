#include "components/LoadSceneOnWavesClearedComponent.h"
#include "assets/SceneAsset.h"
#include "components/WaveSpawnerComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/SceneLoader.h"

REGISTER_COMPONENT(LoadSceneOnWavesClearedComponent);

zorynth::LoadSceneOnWavesClearedComponent::LoadSceneOnWavesClearedComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::LoadSceneOnWavesClearedComponent::Initialize(
    const GameContext &context) {
  if (!m_spawner.IsValid()) {
    Fatal("LoadSceneOnWavesClearedComponent::Initialize: no spawner to "
          "listen to");
  }
  if (m_scene.IsNull()) {
    Fatal("LoadSceneOnWavesClearedComponent::Initialize: no scene to load");
  }
  m_scenes = &context.Scenes;
  m_spawner.Get().Subscribe(HandleOf(*this));
}

void zorynth::LoadSceneOnWavesClearedComponent::Update(const GameContext &) {}

void zorynth::LoadSceneOnWavesClearedComponent::CleanUp(const GameContext &) {
  if (m_spawner.IsValid()) {
    m_spawner.Get().Unsubscribe(HandleOf(*this));
  }
  m_scenes = nullptr;
}

void zorynth::LoadSceneOnWavesClearedComponent::Describe(
    FieldVisitor &visitor) {
  Handle<WaveSpawnerComponent> spawner = m_spawner;
  visitor.Field("spawner", spawner);
  SetSpawner(spawner);
  visitor.Field("scene", m_scene);
}

void zorynth::LoadSceneOnWavesClearedComponent::OnAllWavesCleared(
    Handle<WaveSpawnerComponent>) {
  if (m_scenes == nullptr) {
    Fatal("LoadSceneOnWavesClearedComponent::OnAllWavesCleared: the "
          "component is not initialized");
  }
  m_scenes->RequestLoad(m_scene.GetKey());
}

void zorynth::LoadSceneOnWavesClearedComponent::SetSpawner(
    Handle<WaveSpawnerComponent> spawner) {
  if (spawner.IsValid() && spawner.Get().GetOwner() != GetOwner()) {
    Fatal("LoadSceneOnWavesClearedComponent::SetSpawner: spawner owned by "
          "another entity");
  }
  m_spawner = spawner;
}
