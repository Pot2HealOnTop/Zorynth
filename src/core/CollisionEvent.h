#ifndef __COLLISION_EVENT
#define __COLLISION_EVENT

#include "core/Handle.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class ColliderComponent;
class Entity;

enum class CollisionEventType {
  Hit,
  HitEnd,
  BeginOverlap,
  StayOverlap,
  EndOverlap,
  Sleep,
  Wake,
};

// Vu depuis le collider receveur (Self). Normal pointe de Other vers Self :
// c'est la direction qui éloigne le receveur de l'autre collider.
// Other / OtherEntity sont invalides pour Sleep / Wake, et peuvent l'être pour
// un événement de fin si l'autre collider vient d'être détruit.
struct CollisionEvent {
  CollisionEventType Type = CollisionEventType::Hit;
  Handle<ColliderComponent> Self{};
  Handle<ColliderComponent> Other{};
  Handle<Entity> OtherEntity{};
  sf::Vector2f Normal{};
  float Depth = 0.f;
  sf::Vector2f Point{};
  sf::Vector2f RelativeVelocity{};
};
} // namespace zorynth

#endif // __COLLISION_EVENT
