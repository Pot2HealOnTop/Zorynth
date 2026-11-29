#ifndef __GAME
#define __GAME

#include "InputManager.h"
#include <SFML/Graphics/RenderWindow.hpp>
namespace zorynth {
class Game {
public:
  Game();
  // Game shouldn't be copy at any time and for any reason, ensure this
  // behaviour by deleting each move/copy ctor
  Game(const Game &) = delete;
  Game &operator=(const Game &) = delete;
  Game(Game &&) = delete;
  Game &operator=(Game &&) = delete;
  ~Game();

  void Initialize();
  void Update();
  void CleanUp();

private:
  sf::RenderWindow m_window;
  sf::Clock m_frameClock;
  InputManager m_inputManager;
};
} // namespace zorynth

#endif // __GAME
