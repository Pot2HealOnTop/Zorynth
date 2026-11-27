#ifndef __GAME_CONTEXT
#define __GAME_CONTEXT

#include <SFML/System/Time.hpp>
namespace zorynth {
struct GameContext {
public:
  sf::Time ElapsedTime{};
};
} // namespace zorynth

#endif // __GAME_CONTEXT
