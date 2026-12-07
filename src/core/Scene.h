#ifndef __SCENE
#define __SCENE

#include "assets/AssetKey.h"
#include "core/World.h"
#include "ui/UIRoot.h"

namespace zorynth {
class AssetManager;
class SceneAsset;
struct GameContext;
class Scene {
public:
  explicit Scene(AssetManager &assets) : m_world(assets) {}
  Scene(const Scene &) = delete;
  Scene(Scene &&) = delete;
  Scene &operator=(const Scene &) = delete;
  Scene &operator=(Scene &&) = delete;
  ~Scene() = default;

  void Initialize(GameContext &context, AssetKey<SceneAsset> sceneKey);
  void Update(GameContext &context);
  void Render(sf::RenderTarget &target);
  void CleanUp(GameContext &context);

  World &GetWorld() { return m_world; }
  RenderManager &GetRenderer() { return m_world.GetRenderer(); }
  PhysicsManager &GetPhysics() { return m_world.GetPhysics(); }
  CameraManager &GetCameras() { return m_world.GetCameras(); }
  UIRoot &GetUI() { return m_ui; }

private:
  World m_world;
  UIRoot m_ui;
};
} // namespace zorynth

#endif // __SCENE
