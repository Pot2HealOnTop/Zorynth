#ifndef __LOAD_SCENE_ON_WAVES_CLEARED_COMPONENT
#define __LOAD_SCENE_ON_WAVES_CLEARED_COMPONENT

#include "assets/SoftAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/IWaveListener.h"

namespace zorynth {
class SceneAsset;
class SceneLoader;

class LoadSceneOnWavesClearedComponent : public Component,
                                         public IWaveListener {
public:
  explicit LoadSceneOnWavesClearedComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnAllWavesCleared(Handle<WaveSpawnerComponent> spawner) override;

  void SetSpawner(Handle<WaveSpawnerComponent> spawner);
  Handle<WaveSpawnerComponent> GetSpawner() { return m_spawner; }
  Handle<const WaveSpawnerComponent> GetSpawner() const { return m_spawner; }

  void SetScene(SoftAsset<SceneAsset> scene) { m_scene = scene; }
  SoftAsset<SceneAsset> GetScene() const { return m_scene; }

private:
  Handle<WaveSpawnerComponent> m_spawner;
  SoftAsset<SceneAsset> m_scene;
  SceneLoader *m_scenes = nullptr;
};
} // namespace zorynth

#endif // __LOAD_SCENE_ON_WAVES_CLEARED_COMPONENT
