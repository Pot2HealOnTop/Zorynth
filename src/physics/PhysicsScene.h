#ifndef __PHYSICS_SCENE
#define __PHYSICS_SCENE

#include "physics/CollisionChannel.h"
#include "physics/ContactTable.h"
#include "physics/Geometry.h"
#include "physics/PhysicsTypes.h"
#ifdef ZORYNTH_DEBUG
#include "debug/PhysicsDebugDraw.h"
#endif
#include "physics/SpatialGrid.h"
#include <cstddef>
#include <cstdint>

namespace zorynth::physics {
class PhysicsScene {
public:
  static constexpr std::size_t MaxMovableBodies = 512;
  static constexpr std::size_t MaxStaticBodies = 4096;
  static constexpr std::size_t MaxBodies = MaxMovableBodies + MaxStaticBodies;
  static constexpr std::size_t MaxPairs = 8192;
  static constexpr std::size_t MaxEvents = 1024;

  PhysicsScene();
  PhysicsScene(const PhysicsScene &) = delete;
  PhysicsScene(PhysicsScene &&) = delete;
  PhysicsScene &operator=(const PhysicsScene &) = delete;
  PhysicsScene &operator=(PhysicsScene &&) = delete;
  ~PhysicsScene() = default;

  BodyId CreateBody(const BodyDesc &desc);
  void DestroyBody(BodyId body);
  bool IsValid(BodyId body) const;
  int GetBodyCount() const;

  void SetTransform(BodyId body, sf::Vector2f position, sf::Angle rotation);
  sf::Vector2f GetPosition(BodyId body) const;
  sf::Angle GetRotation(BodyId body) const;
  void SetDesiredVelocity(BodyId body, sf::Vector2f velocity);
  sf::Vector2f GetDesiredVelocity(BodyId body) const;
  sf::Vector2f GetEffectiveVelocity(BodyId body) const;

  void SetShape(BodyId body, const Shape &localShape);
  const Shape &GetLocalShape(BodyId body) const;
  const Shape &GetWorldShape(BodyId body) const;
  const Aabb &GetBounds(BodyId body) const;
  Mobility GetMobility(BodyId body) const;

  void SetTrigger(BodyId body, bool isTrigger);
  bool IsTrigger(BodyId body) const;
  void SetProfile(BodyId body, const CollisionProfile &profile);
  void SetChannel(BodyId body, CollisionChannel channel);
  void SetResponse(BodyId body, CollisionChannel channel,
                   CollisionResponse response);
  const CollisionProfile &GetProfile(BodyId body) const;
  void SetWeight(BodyId body, float weight);
  float GetWeight(BodyId body) const;
  void SetEnabled(BodyId body, bool isEnabled);
  bool IsEnabled(BodyId body) const;
  void SetBullet(BodyId body, bool isBullet);
  void SetGenerateOverlapEvents(BodyId body, bool generate);
  void SetGenerateStayEvents(BodyId body, bool generate);
  void SetUserData(BodyId body, std::uint64_t userData);
  std::uint64_t GetUserData(BodyId body) const;
  bool IsSleeping(BodyId body) const;

  void SetActiveRegion(const Aabb &region);
  void ClearActiveRegion();
  bool HasActiveRegion() const { return m_hasActiveRegion; }
  const Aabb &GetActiveRegion() const { return m_activeRegion; }

  // Renvoie le nombre de pas fixes simulés.
  int Step(float frameSeconds);

  // Les événements s'accumulent (Step, DestroyBody, SetEnabled) jusqu'à
  // ClearEvents : l'appelant les lit puis vide le buffer.
  int GetEventCount() const { return m_eventCount; }
  const ContactEvent &GetEvent(int index) const;
  void ClearEvents() { m_eventCount = 0; }

  bool Raycast(sf::Vector2f origin, sf::Vector2f direction, float maxDistance,
               const QueryFilter &filter, RaycastHit &outHit);
  int RaycastAll(sf::Vector2f origin, sf::Vector2f direction,
                 float maxDistance, const QueryFilter &filter,
                 RaycastHit *outHits, int capacity);
  int OverlapCircle(sf::Vector2f center, float radius,
                    const QueryFilter &filter, OverlapHit *outHits,
                    int capacity);
  int OverlapBox(sf::Vector2f center, sf::Vector2f halfExtents,
                 sf::Angle rotation, const QueryFilter &filter,
                 OverlapHit *outHits, int capacity);

#ifdef ZORYNTH_DEBUG
  void DrawDebug(IDebugRenderer &renderer,
                 const DebugDrawOptions &options) const;
#endif

  const Settings &GetSettings() const { return m_settings; }
  void SetSettings(const Settings &settings);
  const Stats &GetStats() const { return m_stats; }

private:
  std::uint32_t ResolveSlot(BodyId body) const;
  BodyId MakeBodyId(std::uint32_t slot) const;
  bool IsMovable(std::uint32_t slot) const;
  bool IsSimulated(std::uint32_t slot) const;
  void UpdateWorldShape(std::uint32_t slot);
  void MarkStaticGridDirtyIfStatic(std::uint32_t slot);
  void AddToMobilityList(std::uint32_t slot);
  void RemoveFromMobilityList(std::uint32_t slot);
  void PushEvent(const ContactEvent &event);
  void PushBodyEvent(ContactEventType type, std::uint32_t slot);
  void PushContactEvent(ContactEventType type, const ContactRecord &record);
  void EndContactsOf(std::uint32_t slot);
  CollisionResponse EvaluatePair(std::uint32_t slotA,
                                 std::uint32_t slotB) const;
  bool WantsOverlapEvents(std::uint32_t slotA, std::uint32_t slotB) const;

  void RefreshStaticGrid();
  void UpdateSleepStates();
  void PutToSleep(std::uint32_t slot);
  void WakeUp(std::uint32_t slot);
  void DepenetrateFromStatics(std::uint32_t slot);

  void FixedStep(float deltaSeconds);
  void IntegrateMovables(float deltaSeconds);
  void SweepBullet(std::uint32_t slot, sf::Vector2f displacement);
  void RebuildDynamicGrid();
  void CollectPairs();
  void SolveContacts();
  bool ProcessPair(std::uint32_t slotA, std::uint32_t slotB,
                   CollisionResponse response);
  void ResolveBlock(std::uint32_t slotA, std::uint32_t slotB,
                    const Manifold &contact);
  void MoveBody(std::uint32_t slot, sf::Vector2f offset);
  void RecordContact(std::uint32_t slotA, std::uint32_t slotB,
                     CollisionResponse response, const Manifold &contact);
  void DiffContacts();
  void RefreshContactFlags();

  bool PassesFilter(std::uint32_t slot, const QueryFilter &filter) const;
  int CollectQueryCandidates(const Aabb &bounds, const QueryFilter &filter,
                             std::uint32_t *outSlots);
  int CollectOverlaps(const Shape &queryShape, const QueryFilter &filter,
                      OverlapHit *outHits, int capacity);
  void CheckNotStepping() const;

  // Données par slot (SoA). Un slot reste stable pendant toute la vie du body.
  std::uint32_t m_generations[MaxBodies]{};
  std::uint32_t m_nextFreeSlot[MaxBodies]{};
  std::uint32_t m_listPositions[MaxBodies]{};
  bool m_isAlive[MaxBodies]{};
  Mobility m_mobilities[MaxBodies]{};
  Shape m_localShapes[MaxBodies]{};
  Shape m_worldShapes[MaxBodies]{};
  Aabb m_bounds[MaxBodies]{};
  sf::Vector2f m_positions[MaxBodies]{};
  sf::Angle m_rotations[MaxBodies]{};
  sf::Vector2f m_desiredVelocities[MaxBodies]{};
  sf::Vector2f m_effectiveVelocities[MaxBodies]{};
  CollisionProfile m_profiles[MaxBodies]{};
  float m_weights[MaxBodies]{};
  std::uint64_t m_userData[MaxBodies]{};
  bool m_isTrigger[MaxBodies]{};
  bool m_isEnabled[MaxBodies]{};
  bool m_isSleeping[MaxBodies]{};
  bool m_isBullet[MaxBodies]{};
  bool m_generateOverlapEvents[MaxBodies]{};
  bool m_generateStayEvents[MaxBodies]{};
  bool m_isInContact[MaxBodies]{};
  std::uint32_t m_firstFreeSlot = 0;

  // Listes denses par mobilité : parcourir les mobiles ne touche jamais les
  // statiques.
  std::uint32_t m_movableSlots[MaxMovableBodies]{};
  int m_movableCount = 0;
  std::uint32_t m_staticSlots[MaxStaticBodies]{};
  int m_staticCount = 0;

  struct CandidatePair {
    std::uint32_t SlotA = 0;
    std::uint32_t SlotB = 0;
    CollisionResponse Response = CollisionResponse::Ignore;
  };

  SpatialGrid m_staticGrid{};
  SpatialGrid m_dynamicGrid{};
  bool m_isStaticGridDirty = true;
  std::uint32_t m_queryBuffer[MaxBodies]{};
  CandidatePair m_pairs[MaxPairs]{};
  int m_pairCount = 0;

  ContactTable m_contactTables[2]{};
  ContactTable *m_previousContacts = &m_contactTables[0];
  ContactTable *m_currentContacts = &m_contactTables[1];

  ContactEvent m_events[MaxEvents]{};
  int m_eventCount = 0;

  Aabb m_activeRegion{};
  bool m_hasActiveRegion = false;

  Settings m_settings{};
  Stats m_stats{};
  float m_accumulator = 0.f;
  bool m_isStepping = false;
};
} // namespace zorynth::physics

#endif // __PHYSICS_SCENE
