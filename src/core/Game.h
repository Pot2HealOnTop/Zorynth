#ifndef __GAME
#define __GAME

#include "Scene.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <memory>
#include <vector>
namespace zorynth {
struct GameContext;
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
  GameContext CreateContext();

  sf::RenderWindow m_window;
  sf::Clock m_frameClock;
  // Scene is neither copyable nor movable: store it behind unique_ptr so the
  // vector can grow without invalidating m_activeScene.
  std::vector<std::unique_ptr<Scene>> m_scenes;
  Scene *m_activeScene = nullptr; // non-owning
};
} // namespace zorynth

#endif // __GAME
