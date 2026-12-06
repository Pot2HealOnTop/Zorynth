#ifndef __GAME
#define __GAME

#include "assets/AssetManager.h"
#include "core/InputManager.h"
#include "core/Scene.h"
#include "data/DataSourceRegistry.h"
#include "debug/UIDemoScreen.h"
#include "ui/UIRoot.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>

namespace zorynth {
struct GameContext;

class Game {
public:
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
  void ToggleUIDemo();

  sf::RenderWindow m_window{};
  sf::Clock m_frameClock{};
  InputManager m_inputManager;
  AssetManager m_assets;
  DataSourceRegistry m_dataSources;
  Scene m_scene;
  UIRoot m_ui;
  Handle<UIDemoScreen> m_uiDemo;
};
} // namespace zorynth

#endif // __GAME
