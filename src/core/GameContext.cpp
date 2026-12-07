#include "core/GameContext.h"
#include "core/World.h"

zorynth::GameContext
zorynth::CreateWorldContext(sf::Time elapsedTime, World &world,
                            InputManager &input, AssetManager &assets,
                            DataSourceRegistry &dataSources,
                            SceneLoader &scenes) {
  return GameContext{elapsedTime,        world.GetRenderer(), input,
                     world.GetPhysics(), world.GetCameras(),  assets,
                     dataSources,        scenes};
}
