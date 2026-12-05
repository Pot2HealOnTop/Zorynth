#ifndef __SCENE
#define __SCENE

#include "core/World.h"

namespace zorynth {
class AssetManager;
struct GameContext;
class Scene {
public:
  explicit Scene(AssetManager &assets) : m_world(assets) {}
  Scene(const Scene &) = delete;
  Scene(Scene &&) = delete;
  Scene &operator=(const Scene &) = delete;
  Scene &operator=(Scene &&) = delete;
  ~Scene() = default;

  void Initialize(GameContext &context);
  void Update(GameContext &context);
  void Render(sf::RenderTarget &target);
  void CleanUp(GameContext &context);

  RenderManager &GetRenderer() { return m_world.GetRenderer(); }
  PhysicsManager &GetPhysics() { return m_world.GetPhysics(); }
  CameraManager &GetCameras() { return m_world.GetCameras(); }

private:
  World m_world;
};
} // namespace zorynth

#endif // __SCENE
