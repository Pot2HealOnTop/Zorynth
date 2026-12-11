#include "core/GameContext.h"
#include "core/World.h"

zorynth::GameContext zorynth::CreateWorldContext(
    sf::Time elapsedTime, World &world, InputManager &input,
    AssetManager &assets, DataSourceRegistry &dataSources, SceneLoader &scenes,
    TimeScaler &time, SoundManager &sounds, MusicManager &music) {
  return GameContext{elapsedTime,
                     world.GetRenderer(),
                     input,
                     world.GetPhysics(),
                     world.GetCameras(),
                     assets,
                     dataSources,
                     scenes,
                     time,
                     world.GetCommands(),
                     world.GetRandom(),
                     world.GetParticles(),
                     sounds,
                     music};
}
