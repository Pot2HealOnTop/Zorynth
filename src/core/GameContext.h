#ifndef __GAME_CONTEXT
#define __GAME_CONTEXT

#include <SFML/System/Time.hpp>

namespace zorynth {
class RenderManager;
class InputManager;

struct GameContext {
public:
  sf::Time ElapsedTime{};
  RenderManager &Renderer;
  InputManager &Input;
};
} // namespace zorynth

#endif // __GAME_CONTEXT
