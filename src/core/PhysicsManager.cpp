#include "core/PhysicsManager.h"
#include "core/Fatal.h"
#include "physics/PhysicsError.h"

namespace {
constexpr int GenerationShift = 32;
constexpr std::uint64_t IndexMask = 0xFFFFFFFFull;

void FatalFromPhysics(const char *message) { zorynth::Fatal(message); }
} // namespace

zorynth::PhysicsManager::PhysicsManager() {
  physics::SetErrorHandler(FatalFromPhysics);
}

void zorynth::PhysicsManager::Step(sf::Time elapsed) {
  m_scene.Step(elapsed.asSeconds());
}

void zorynth::PhysicsManager::DispatchEvents() {
  // TODO tâche 6 : relayer les événements vers les ICollisionListener.
  m_scene.ClearEvents();
}

std::uint64_t zorynth::PhysicsManager::EncodeUserData(ZObjectId id) {
  return (static_cast<std::uint64_t>(id.Generation) << GenerationShift) |
         static_cast<std::uint64_t>(id.Index);
}

zorynth::ZObjectId zorynth::PhysicsManager::DecodeUserData(
    std::uint64_t userData) {
  return {static_cast<std::uint32_t>(userData & IndexMask),
          static_cast<std::uint32_t>(userData >> GenerationShift)};
}
