#ifndef __GAME_CONTEXT
#define __GAME_CONTEXT

#include <SFML/System/Time.hpp>

namespace zorynth {
class RenderManager;
class InputManager;
class PhysicsManager;
class RandomGenerator;
class CameraManager;
class CommandQueue;
class AssetManager;
class DataSourceRegistry;
class SceneLoader;
class TimeScaler;
class ParticleManager;
class MusicManager;
class SoundManager;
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
  TimeScaler &Time;
  CommandQueue &Commands;
  RandomGenerator &Random;
  ParticleManager &Particles;
  SoundManager &Sounds;
  MusicManager &Music;
};

GameContext CreateWorldContext(sf::Time elapsedTime, World &world,
                               InputManager &input, AssetManager &assets,
                               DataSourceRegistry &dataSources,
                               SceneLoader &scenes, TimeScaler &time,
                               SoundManager &sounds, MusicManager &music);
} // namespace zorynth

#endif // __GAME_CONTEXT
