#ifndef __GAME
#define __GAME

#include "core/InputManager.h"
#include "core/Scene.h"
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

  sf::RenderWindow m_window{};
  sf::Clock m_frameClock{};
  InputManager m_inputManager;
  Scene m_scene{};
};
} // namespace zorynth

#endif // __GAME
