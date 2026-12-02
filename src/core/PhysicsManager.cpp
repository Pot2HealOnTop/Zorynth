#include "core/PhysicsManager.h"
#include "components/ColliderComponent.h"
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

void zorynth::PhysicsManager::Register(Handle<ColliderComponent> collider) {
  if (!collider.IsValid()) {
    Fatal("PhysicsManager::Register: invalid collider");
  }
  ColliderComponent &component = collider.Get();
  if (component.IsRegistered()) {
    Fatal("PhysicsManager::Register: collider already registered");
  }
  const bool isMovable = component.GetMobility() == physics::Mobility::Movable;
  if (isMovable && m_movableCount >= MaxMovableColliders) {
    Fatal("PhysicsManager::Register: movable collider capacity exceeded");
  }
  if (!isMovable && m_staticCount >= MaxStaticColliders) {
    Fatal("PhysicsManager::Register: static collider capacity exceeded");
  }

  physics::BodyDesc desc{};
  desc.LocalShape = component.BuildLocalShape();
  desc.BodyMobility = component.GetMobility();
  desc.IsTrigger = component.IsTrigger();
  desc.IsEnabled = component.IsEnabled();
  desc.IsBullet = component.IsBullet();
  desc.GenerateOverlapEvents = component.GetGenerateOverlapEvents();
  desc.GenerateStayEvents = component.GetGenerateStayEvents();
  desc.Profile = component.GetProfile();
  desc.Weight = component.GetWeight();
  desc.UserData = EncodeUserData(collider.GetId());
  component.ComputeBodyPose(desc.Position, desc.Rotation);

  component.m_body = m_scene.CreateBody(desc);
  component.m_physics = this;
  if (isMovable) {
    component.m_registrationIndex = static_cast<std::uint32_t>(m_movableCount);
    m_movableColliders[m_movableCount] = collider;
    m_movableCount++;
  } else {
    component.m_registrationIndex = static_cast<std::uint32_t>(m_staticCount);
    m_staticColliders[m_staticCount] = collider;
    m_staticCount++;
  }
}

void zorynth::PhysicsManager::Unregister(Handle<ColliderComponent> collider) {
  if (!collider.IsValid()) {
    Fatal("PhysicsManager::Unregister: invalid collider");
  }
  ColliderComponent &component = collider.Get();
  if (component.m_physics != this || !m_scene.IsValid(component.m_body)) {
    Fatal("PhysicsManager::Unregister: collider not registered");
  }

  const bool isMovable = component.GetMobility() == physics::Mobility::Movable;
  Handle<ColliderComponent> *colliders =
      isMovable ? m_movableColliders : m_staticColliders;
  std::size_t &count = isMovable ? m_movableCount : m_staticCount;
  const std::size_t index = component.m_registrationIndex;
  const std::size_t lastIndex = count - 1;
  if (index != lastIndex) {
    colliders[index] = colliders[lastIndex];
    colliders[index].Get().m_registrationIndex =
        static_cast<std::uint32_t>(index);
  }
  colliders[lastIndex].Reset();
  count--;

  m_scene.DestroyBody(component.m_body);
  component.m_body = {};
  component.m_physics = nullptr;
}

void zorynth::PhysicsManager::Step(sf::Time elapsed) {
  SyncIn();
  if (m_scene.Step(elapsed.asSeconds()) > 0) {
    SyncOut();
  }
}

void zorynth::PhysicsManager::DispatchEvents() {
  // TODO tâche 6 : relayer les événements vers les ICollisionListener.
  m_scene.ClearEvents();
}

void zorynth::PhysicsManager::SyncIn() {
  for (std::size_t index = 0; index < m_movableCount; index++) {
    ColliderComponent &collider = m_movableColliders[index].Get();
    collider.PushPoseToBody();
    m_scene.SetDesiredVelocity(collider.m_body, collider.GetDesiredVelocity());
  }
}

void zorynth::PhysicsManager::SyncOut() {
  for (std::size_t index = 0; index < m_movableCount; index++) {
    ColliderComponent &collider = m_movableColliders[index].Get();
    if (collider.IsEnabled() && !m_scene.IsSleeping(collider.m_body)) {
      collider.PullPositionFromBody();
    }
  }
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
