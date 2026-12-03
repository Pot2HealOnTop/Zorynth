#ifndef __PHYSICS_QUERY
#define __PHYSICS_QUERY

#include "core/Handle.h"
#include "physics/CollisionChannel.h"
#include <SFML/System/Vector2.hpp>
#include <cstdint>

namespace zorynth {
class ColliderComponent;
class Entity;

struct CollisionQueryFilter {
  std::uint32_t ChannelMask = physics::AllChannelsMask;
  bool IncludeTriggers = true;
  bool IncludeSleeping = false;
  Handle<const ColliderComponent> IgnoredCollider{};
};

struct RaycastResult {
  Handle<ColliderComponent> Collider{};
  Handle<Entity> OwnerEntity{};
  sf::Vector2f Point{};
  sf::Vector2f Normal{};
  float Distance = 0.f;
};

struct OverlapResult {
  Handle<ColliderComponent> Collider{};
  Handle<Entity> OwnerEntity{};
};
} // namespace zorynth

#endif // __PHYSICS_QUERY
