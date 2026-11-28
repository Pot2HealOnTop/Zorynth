#ifndef __GAME
#define __GAME

#include "Scene.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Clock.hpp>
namespace zorynth {
struct GameContext;
class Game {
public:
  Game() = default;
  Game(const Game &) = delete;
  Game &operator=(const Game &) = delete;
  Game(Game &&) = delete;
  Game &operator=(Game &&) = delete;
  ~Game() = default;

  void Initialize();
  void Update();
  void CleanUp();

private:
  GameContext CreateContext();

  sf::RenderWindow m_window{};
  sf::Clock m_frameClock{};
  Scene m_scene{};
};
} // namespace zorynth

#endif // __GAME
