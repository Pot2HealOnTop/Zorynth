#ifndef __GAME
#define __GAME

#include "assets/AssetHandle.h"
#include "assets/AssetManager.h"
#include "audio/MusicManager.h"
#include "audio/SoundManager.h"
#include "core/InputManager.h"
#include "core/Scene.h"
#include "core/SceneLoader.h"
#include "core/TimeScaler.h"
#include "data/DataSourceRegistry.h"
#include "ui/UIScreen.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
#include <memory>

namespace zorynth {
class DataSourcesAsset;
class SceneAsset;
struct GameContext;

class Game {
public:
  static constexpr int MaxSharedSourceAssets = 8;

  explicit Game(AssetKey<SceneAsset> startScene);
  Game(const Game &) = delete;
  Game &operator=(const Game &) = delete;
  Game(Game &&) = delete;
  Game &operator=(Game &&) = delete;
  ~Game();

  void Initialize();
  void Update();
  void CleanUp();

private:
  GameContext CreateContext();
  void LoadSharedSources();
  void LoadScene(AssetKey<SceneAsset> sceneKey);
  void ApplyPendingSceneLoad();
  void CloseWhenQuitRequested();
#ifdef ZORYNTH_DEBUG
  void ToggleUIDemo();
#endif

  AssetKey<SceneAsset> m_startScene;
  sf::RenderWindow m_window{};
  sf::Clock m_frameClock{};
  InputManager m_inputManager;
  AssetManager m_assets;
  DataSourceRegistry m_dataSources;
  AssetHandle<DataSourcesAsset> m_sharedSources[MaxSharedSourceAssets]{};
  SceneLoader m_sceneLoader;
  TimeScaler m_timeScaler;
  SoundManager m_sounds;
  MusicManager m_music;
  std::unique_ptr<Scene> m_scene;
#ifdef ZORYNTH_DEBUG
  Handle<UIScreen> m_uiDemo;
#endif
};
} // namespace zorynth

#endif // __GAME
