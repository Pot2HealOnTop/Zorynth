#ifndef __GAME
#define __GAME

#include "assets/AssetHandle.h"
#include "assets/AssetManager.h"
#include "core/InputManager.h"
#include "core/Scene.h"
#include "data/DataSourceRegistry.h"
#include "ui/UIRoot.h"
#ifdef ZORYNTH_DEBUG
#include "debug/UIDemoScreen.h"
#endif
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>

namespace zorynth {
class DataSourcesAsset;
struct GameContext;

class Game {
public:
  static constexpr int MaxSharedSourceAssets = 8;

  Game();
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
#ifdef ZORYNTH_DEBUG
  void ToggleUIDemo();
#endif

  sf::RenderWindow m_window{};
  sf::Clock m_frameClock{};
  InputManager m_inputManager;
  AssetManager m_assets;
  DataSourceRegistry m_dataSources;
  AssetHandle<DataSourcesAsset> m_sharedSources[MaxSharedSourceAssets]{};
  Scene m_scene;
  UIRoot m_ui;
#ifdef ZORYNTH_DEBUG
  Handle<UIDemoScreen> m_uiDemo;
#endif
};
} // namespace zorynth

#endif // __GAME
