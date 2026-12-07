#ifndef __LOAD_SCENE_ON_DEATH_COMPONENT
#define __LOAD_SCENE_ON_DEATH_COMPONENT

#include "assets/SoftAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"

namespace zorynth {
class SceneAsset;
class SceneLoader;

class LoadSceneOnDeathComponent : public Component, public IHealthListener {
public:
  explicit LoadSceneOnDeathComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDeath(Handle<HealthComponent> health) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  Handle<const HealthComponent> GetHealth() const { return m_health; }

  void SetScene(SoftAsset<SceneAsset> scene) { m_scene = scene; }
  SoftAsset<SceneAsset> GetScene() const { return m_scene; }

private:
  Handle<HealthComponent> m_health;
  SoftAsset<SceneAsset> m_scene;
  SceneLoader *m_scenes = nullptr;
};
} // namespace zorynth

#endif // __LOAD_SCENE_ON_DEATH_COMPONENT
