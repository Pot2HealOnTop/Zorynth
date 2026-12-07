#include "core/PhysicsManager.h"
#include "components/ColliderComponent.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/ICollisionListener.h"
#ifdef ZORYNTH_DEBUG
#include "debug/PhysicsDebugRenderer.h"
#endif
#include "physics/PhysicsError.h"

namespace {
constexpr int GenerationShift = 32;
constexpr std::uint64_t IndexMask = 0xFFFFFFFFull;

void FatalFromPhysics(const char *message) { zorynth::Fatal(message); }

zorynth::CollisionEventType ToEngineType(zorynth::physics::ContactEventType type) {
  switch (type) {
  case zorynth::physics::ContactEventType::HitBegin:
    return zorynth::CollisionEventType::Hit;
  case zorynth::physics::ContactEventType::HitEnd:
    return zorynth::CollisionEventType::HitEnd;
  case zorynth::physics::ContactEventType::OverlapBegin:
    return zorynth::CollisionEventType::BeginOverlap;
  case zorynth::physics::ContactEventType::OverlapStay:
    return zorynth::CollisionEventType::StayOverlap;
  case zorynth::physics::ContactEventType::OverlapEnd:
    return zorynth::CollisionEventType::EndOverlap;
  case zorynth::physics::ContactEventType::Sleep:
    return zorynth::CollisionEventType::Sleep;
  case zorynth::physics::ContactEventType::Wake:
    return zorynth::CollisionEventType::Wake;
  }
  return zorynth::CollisionEventType::Hit;
}

zorynth::ICollisionListener *AsListener(zorynth::ZObject &object) {
  return dynamic_cast<zorynth::ICollisionListener *>(&object);
}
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
  m_registry = component.GetRegistry();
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

void zorynth::PhysicsManager::SyncPosesFromTransforms() {
  for (std::size_t index = 0; index < m_movableCount; index++) {
    m_movableColliders[index].Get().PushPoseToBody();
  }
  for (std::size_t index = 0; index < m_staticCount; index++) {
    m_staticColliders[index].Get().PushPoseToBody();
  }
}

void zorynth::PhysicsManager::Subscribe(Handle<ColliderComponent> collider,
                                        Handle<ZObject> listener) {
  if (!collider.IsValid() || !listener.IsValid()) {
    Fatal("PhysicsManager::Subscribe: invalid collider or listener");
  }
  if (AsListener(listener.Get()) == nullptr) {
    Fatal("PhysicsManager::Subscribe: listener does not implement "
          "ICollisionListener");
  }
  ColliderComponent &component = collider.Get();
  for (int index = 0; index < component.m_listenerCount; index++) {
    if (component.m_listeners[index] == listener) {
      Fatal("PhysicsManager::Subscribe: listener already subscribed");
    }
  }
  if (component.m_listenerCount >= ColliderComponent::MaxListeners) {
    Fatal("PhysicsManager::Subscribe: listener capacity exceeded");
  }
  component.m_listeners[component.m_listenerCount] = listener;
  component.m_listenerCount++;
}

void zorynth::PhysicsManager::Unsubscribe(Handle<ColliderComponent> collider,
                                          Handle<ZObject> listener) {
  if (!collider.IsValid()) {
    return;
  }
  ColliderComponent &component = collider.Get();
  for (int index = 0; index < component.m_listenerCount; index++) {
    if (component.m_listeners[index] == listener) {
      for (int next = index + 1; next < component.m_listenerCount; next++) {
        component.m_listeners[next - 1] = component.m_listeners[next];
      }
      component.m_listenerCount--;
      component.m_listeners[component.m_listenerCount].Reset();
      return;
    }
  }
  Fatal("PhysicsManager::Unsubscribe: listener not subscribed");
}

bool zorynth::PhysicsManager::Raycast(sf::Vector2f origin,
                                      sf::Vector2f direction,
                                      float maxDistance,
                                      const CollisionQueryFilter &filter,
                                      RaycastResult &outResult) {
  physics::RaycastHit hit{};
  if (!m_scene.Raycast(origin, direction, maxDistance, ToLibraryFilter(filter),
                       hit)) {
    return false;
  }
  return ToRaycastResult(hit, outResult);
}

int zorynth::PhysicsManager::RaycastAll(sf::Vector2f origin,
                                        sf::Vector2f direction,
                                        float maxDistance,
                                        const CollisionQueryFilter &filter,
                                        RaycastResult *outResults,
                                        int capacity) {
  const int hitCount =
      m_scene.RaycastAll(origin, direction, maxDistance,
                         ToLibraryFilter(filter), m_raycastBuffer,
                         ClampCapacity(capacity));
  int resultCount = 0;
  for (int index = 0; index < hitCount; index++) {
    if (ToRaycastResult(m_raycastBuffer[index], outResults[resultCount])) {
      resultCount++;
    }
  }
  return resultCount;
}

int zorynth::PhysicsManager::OverlapCircle(sf::Vector2f center, float radius,
                                           const CollisionQueryFilter &filter,
                                           OverlapResult *outResults,
                                           int capacity) {
  const int hitCount =
      m_scene.OverlapCircle(center, radius, ToLibraryFilter(filter),
                            m_overlapBuffer, ClampCapacity(capacity));
  return ToOverlapResults(hitCount, outResults);
}

int zorynth::PhysicsManager::OverlapBox(sf::Vector2f center,
                                        sf::Vector2f halfExtents,
                                        sf::Angle rotation,
                                        const CollisionQueryFilter &filter,
                                        OverlapResult *outResults,
                                        int capacity) {
  const int hitCount = m_scene.OverlapBox(center, halfExtents, rotation,
                                          ToLibraryFilter(filter),
                                          m_overlapBuffer,
                                          ClampCapacity(capacity));
  return ToOverlapResults(hitCount, outResults);
}

zorynth::physics::QueryFilter zorynth::PhysicsManager::ToLibraryFilter(
    const CollisionQueryFilter &filter) const {
  physics::QueryFilter libraryFilter{};
  libraryFilter.ChannelMask = filter.ChannelMask;
  libraryFilter.IncludeTriggers = filter.IncludeTriggers;
  libraryFilter.IncludeSleeping = filter.IncludeSleeping;
  if (filter.IgnoredCollider.IsValid()) {
    libraryFilter.IgnoredBody = filter.IgnoredCollider.Get().GetBodyId();
  }
  return libraryFilter;
}

bool zorynth::PhysicsManager::ToRaycastResult(const physics::RaycastHit &hit,
                                              RaycastResult &outResult) const {
  const Handle<ColliderComponent> collider = ResolveCollider(hit.UserData);
  if (!collider.IsValid()) {
    return false;
  }
  outResult.Collider = collider;
  outResult.OwnerEntity = collider.Get().GetOwner();
  outResult.Point = hit.Point;
  outResult.Normal = hit.Normal;
  outResult.Distance = hit.Distance;
  return true;
}

int zorynth::PhysicsManager::ToOverlapResults(int hitCount,
                                              OverlapResult *outResults) const {
  int resultCount = 0;
  for (int index = 0; index < hitCount; index++) {
    const Handle<ColliderComponent> collider =
        ResolveCollider(m_overlapBuffer[index].UserData);
    if (!collider.IsValid()) {
      continue;
    }
    outResults[resultCount].Collider = collider;
    outResults[resultCount].OwnerEntity = collider.Get().GetOwner();
    resultCount++;
  }
  return resultCount;
}

int zorynth::PhysicsManager::ClampCapacity(int capacity) {
  if (capacity < 0) {
    Fatal("PhysicsManager: negative query capacity");
  }
  return capacity < MaxQueryResults ? capacity : MaxQueryResults;
}

#ifdef ZORYNTH_DEBUG
void zorynth::PhysicsManager::DrawDebug(sf::RenderTarget &target) const {
  debug::PhysicsDebugRenderer renderer(target);
  m_scene.DrawDebug(renderer, m_debugDrawOptions);
}
#endif

// Le buffer est relu par index jusqu'à son compte courant : un collider
// détruit pendant un callback ajoute ses événements de fin, qui sont ainsi
// dispatchés dans la même passe.
void zorynth::PhysicsManager::DispatchEvents() {
  for (int index = 0; index < m_scene.GetEventCount(); index++) {
    const physics::ContactEvent raw = m_scene.GetEvent(index);
    const Handle<ColliderComponent> colliderA = ResolveCollider(raw.UserDataA);
    const CollisionEventType type = ToEngineType(raw.Type);

    if (type == CollisionEventType::Sleep || type == CollisionEventType::Wake) {
      CollisionEvent event{};
      event.Type = type;
      event.Self = colliderA;
      Notify(event);
      continue;
    }

    const Handle<ColliderComponent> colliderB = ResolveCollider(raw.UserDataB);
    CollisionEvent eventForA{};
    eventForA.Type = type;
    eventForA.Self = colliderA;
    eventForA.Other = colliderB;
    eventForA.OtherEntity =
        colliderB.IsValid() ? colliderB.Get().GetOwner() : Handle<Entity>{};
    eventForA.Normal = -raw.Normal;
    eventForA.Depth = raw.Depth;
    eventForA.Point = raw.Point;
    eventForA.RelativeVelocity = raw.RelativeVelocity;
    Notify(eventForA);

    CollisionEvent eventForB = eventForA;
    eventForB.Self = colliderB;
    eventForB.Other = colliderA;
    eventForB.OtherEntity =
        colliderA.IsValid() ? colliderA.Get().GetOwner() : Handle<Entity>{};
    eventForB.Normal = raw.Normal;
    eventForB.RelativeVelocity = -raw.RelativeVelocity;
    Notify(eventForB);
  }
  m_scene.ClearEvents();
}

zorynth::Handle<zorynth::ColliderComponent>
zorynth::PhysicsManager::ResolveCollider(std::uint64_t userData) const {
  if (m_registry == nullptr) {
    return {};
  }
  ZObject *object = m_registry->Resolve(DecodeUserData(userData));
  ColliderComponent *collider = dynamic_cast<ColliderComponent *>(object);
  return collider != nullptr ? HandleOf(*collider) : Handle<ColliderComponent>{};
}

// Les abonnés sont copiés avant l'appel : un callback peut s'abonner, se
// désabonner ou détruire des objets sans invalider la boucle.
void zorynth::PhysicsManager::Notify(const CollisionEvent &event) const {
  if (!event.Self.IsValid()) {
    return;
  }
  const ColliderComponent &collider = event.Self.Get();
  Handle<ZObject> listeners[ColliderComponent::MaxListeners]{};
  const int listenerCount = collider.m_listenerCount;
  for (int index = 0; index < listenerCount; index++) {
    listeners[index] = collider.m_listeners[index];
  }

  for (int index = 0; index < listenerCount; index++) {
    if (!listeners[index].IsValid()) {
      continue;
    }
    ICollisionListener *listener = AsListener(listeners[index].Get());
    if (listener == nullptr) {
      continue;
    }
    switch (event.Type) {
    case CollisionEventType::Hit:
      listener->OnHit(event);
      break;
    case CollisionEventType::HitEnd:
      listener->OnHitEnd(event);
      break;
    case CollisionEventType::BeginOverlap:
      listener->OnBeginOverlap(event);
      break;
    case CollisionEventType::StayOverlap:
      listener->OnStayOverlap(event);
      break;
    case CollisionEventType::EndOverlap:
      listener->OnEndOverlap(event);
      break;
    case CollisionEventType::Sleep:
      listener->OnSleep(event);
      break;
    case CollisionEventType::Wake:
      listener->OnWake(event);
      break;
    }
  }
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
