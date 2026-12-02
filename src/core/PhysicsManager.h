#ifndef __PHYSICS_MANAGER
#define __PHYSICS_MANAGER

#include "core/ZObject.h"
#include "physics/PhysicsScene.h"
#include <SFML/System/Time.hpp>
#include <cstdint>

namespace zorynth {
class PhysicsManager {
public:
  PhysicsManager();
  PhysicsManager(const PhysicsManager &) = delete;
  PhysicsManager(PhysicsManager &&) = delete;
  PhysicsManager &operator=(const PhysicsManager &) = delete;
  PhysicsManager &operator=(PhysicsManager &&) = delete;
  ~PhysicsManager() = default;

  void Step(sf::Time elapsed);
  void DispatchEvents();

  physics::PhysicsScene &GetScene() { return m_scene; }
  const physics::PhysicsScene &GetScene() const { return m_scene; }

private:
  static std::uint64_t EncodeUserData(ZObjectId id);
  static ZObjectId DecodeUserData(std::uint64_t userData);

  physics::PhysicsScene m_scene;
};
} // namespace zorynth

#endif // __PHYSICS_MANAGER
