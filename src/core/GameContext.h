#ifndef __GAME_CONTEXT
#define __GAME_CONTEXT

#include <SFML/System/Time.hpp>

namespace zorynth {
class RenderManager;
class InputManager;
class PhysicsManager;
class CameraManager;
class AssetManager;
class DataSourceRegistry;
class SceneLoader;
class World;

struct GameContext {
public:
  sf::Time ElapsedTime{};
  RenderManager &Renderer;
  InputManager &Input;
  PhysicsManager &Physics;
  CameraManager &Cameras;
  AssetManager &Assets;
  DataSourceRegistry &DataSources;
  SceneLoader &Scenes;
};

GameContext CreateWorldContext(sf::Time elapsedTime, World &world,
                               InputManager &input, AssetManager &assets,
                               DataSourceRegistry &dataSources,
                               SceneLoader &scenes);
} // namespace zorynth

#endif // __GAME_CONTEXT
