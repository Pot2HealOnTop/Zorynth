#ifndef __DAMAGE_EVENT
#define __DAMAGE_EVENT

#include <SFML/System/Vector2.hpp>

namespace zorynth {
struct DamageEvent {
  float Amount = 0.f;
  sf::Vector2f Direction{};
  float Knockback = 0.f;
  bool IsBleed = false;
};
} // namespace zorynth

#endif // __DAMAGE_EVENT
