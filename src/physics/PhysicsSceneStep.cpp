#include "physics/PhysicsError.h"
#include "physics/PhysicsScene.h"
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include <cmath>

namespace {
constexpr float MillisecondsPerSecond = 1000.f;
constexpr float BulletStepRatio = 0.5f;
constexpr float MinThickness = 1e-3f;
} // namespace

int zorynth::physics::PhysicsScene::Step(float frameSeconds) {
  CheckNotStepping();
  if (frameSeconds < 0.f) {
    ReportError("PhysicsScene::Step: negative frame duration");
  }
  sf::Clock stepClock;
  m_isStepping = true;

  RefreshStaticGrid();
  UpdateSleepStates();

  m_accumulator += frameSeconds;
  m_currentContacts->Clear();
  int subStepCount = 0;
  while (m_accumulator >= m_settings.FixedDelta &&
         subStepCount < m_settings.MaxSubSteps) {
    FixedStep(m_settings.FixedDelta);
    m_accumulator -= m_settings.FixedDelta;
    subStepCount++;
  }
  // Retard trop important (spiral of death) : on abandonne le temps restant.
  if (m_accumulator >= m_settings.FixedDelta) {
    m_accumulator = 0.f;
  }

  if (subStepCount > 0) {
    DiffContacts();
    ContactTable *latest = m_currentContacts;
    m_currentContacts = m_previousContacts;
    m_previousContacts = latest;
    RefreshContactFlags();
  }

  m_isStepping = false;

  m_stats.StaticBodyCount = m_staticCount;
  m_stats.AwakeMovableCount = 0;
  m_stats.SleepingMovableCount = 0;
  for (int index = 0; index < m_movableCount; index++) {
    if (m_isSleeping[m_movableSlots[index]]) {
      m_stats.SleepingMovableCount++;
    } else {
      m_stats.AwakeMovableCount++;
    }
  }
  m_stats.ContactCount = m_previousContacts->GetCount();
  m_stats.EventCount = m_eventCount;
  m_stats.LastSubStepCount = subStepCount;
  m_stats.LastStepMilliseconds =
      stepClock.getElapsedTime().asSeconds() * MillisecondsPerSecond;
  return subStepCount;
}

void zorynth::physics::PhysicsScene::RefreshStaticGrid() {
  if (!m_isStaticGridDirty) {
    return;
  }
  m_staticGrid.Clear();
  for (int index = 0; index < m_staticCount; index++) {
    const std::uint32_t slot = m_staticSlots[index];
    if (m_isEnabled[slot]) {
      m_staticGrid.Insert(slot, m_bounds[slot]);
    }
  }
  m_isStaticGridDirty = false;
}

void zorynth::physics::PhysicsScene::UpdateSleepStates() {
  for (int index = 0; index < m_movableCount; index++) {
    const std::uint32_t slot = m_movableSlots[index];
    if (!m_isEnabled[slot]) {
      continue;
    }
    if (!m_hasActiveRegion) {
      if (m_isSleeping[slot]) {
        WakeUp(slot);
      }
      continue;
    }
    // Hystérésis : on s'endort plus loin qu'on ne se réveille, pour éviter
    // d'osciller quand un body longe le bord de la zone.
    if (!m_isSleeping[slot] &&
        !Overlaps(m_bounds[slot],
                  Expand(m_activeRegion, m_settings.SleepMargin))) {
      PutToSleep(slot);
    } else if (m_isSleeping[slot] &&
               Overlaps(m_bounds[slot],
                        Expand(m_activeRegion, m_settings.WakeMargin))) {
      WakeUp(slot);
    }
  }
}

void zorynth::physics::PhysicsScene::PutToSleep(std::uint32_t slot) {
  EndContactsOf(slot);
  m_isSleeping[slot] = true;
  m_effectiveVelocities[slot] = m_desiredVelocities[slot];
  PushBodyEvent(ContactEventType::Sleep, slot);
}

void zorynth::physics::PhysicsScene::WakeUp(std::uint32_t slot) {
  m_isSleeping[slot] = false;
  PushBodyEvent(ContactEventType::Wake, slot);
  DepenetrateFromStatics(slot);
}

void zorynth::physics::PhysicsScene::DepenetrateFromStatics(
    std::uint32_t slot) {
  for (int iteration = 0; iteration < m_settings.SolverIterations;
       iteration++) {
    bool hasMoved = false;
    const int candidateCount = m_staticGrid.Query(
        m_bounds[slot], m_queryBuffer, static_cast<int>(MaxBodies));
    for (int index = 0; index < candidateCount; index++) {
      const std::uint32_t other = m_queryBuffer[index];
      if (!Overlaps(m_bounds[slot], m_bounds[other]) ||
          EvaluatePair(slot, other) != CollisionResponse::Block) {
        continue;
      }
      const Manifold contact =
          Collide(m_worldShapes[slot], m_worldShapes[other]);
      if (contact.IsColliding && contact.Depth > 0.f) {
        MoveBody(slot, -contact.Normal * contact.Depth);
        hasMoved = true;
      }
    }
    if (!hasMoved) {
      return;
    }
  }
}

void zorynth::physics::PhysicsScene::FixedStep(float deltaSeconds) {
  IntegrateMovables(deltaSeconds);
  RebuildDynamicGrid();
  for (int index = 0; index < m_movableCount; index++) {
    const std::uint32_t slot = m_movableSlots[index];
    if (IsSimulated(slot) && m_isBullet[slot]) {
      SweepBullet(slot, m_desiredVelocities[slot] * deltaSeconds);
      m_dynamicGrid.Insert(slot, m_bounds[slot]);
    }
  }
  CollectPairs();
  SolveContacts();
}

void zorynth::physics::PhysicsScene::IntegrateMovables(float deltaSeconds) {
  for (int index = 0; index < m_movableCount; index++) {
    const std::uint32_t slot = m_movableSlots[index];
    if (!IsSimulated(slot)) {
      continue;
    }
    m_effectiveVelocities[slot] = m_desiredVelocities[slot];
    if (!m_isBullet[slot]) {
      MoveBody(slot, m_desiredVelocities[slot] * deltaSeconds);
    }
  }
}

// Un objet rapide avance par petits déplacements (au plus la moitié de son
// épaisseur) et teste ses contacts à chaque fois, pour ne rien traverser.
void zorynth::physics::PhysicsScene::SweepBullet(std::uint32_t slot,
                                                 sf::Vector2f displacement) {
  const float thickness = ComputeThickness(m_localShapes[slot]);
  const float distance = displacement.length();
  int moveCount = m_settings.MaxBulletSubSteps;
  if (thickness > MinThickness) {
    moveCount = static_cast<int>(
        std::ceil(distance / (thickness * BulletStepRatio)));
  }
  if (moveCount < 1) {
    moveCount = 1;
  }
  if (moveCount > m_settings.MaxBulletSubSteps) {
    moveCount = m_settings.MaxBulletSubSteps;
  }
  const sf::Vector2f stepOffset = displacement / static_cast<float>(moveCount);

  SpatialGrid *grids[] = {&m_staticGrid, &m_dynamicGrid};
  for (int move = 0; move < moveCount; move++) {
    MoveBody(slot, stepOffset);
    for (SpatialGrid *grid : grids) {
      const int candidateCount = grid->Query(m_bounds[slot], m_queryBuffer,
                                             static_cast<int>(MaxBodies));
      for (int index = 0; index < candidateCount; index++) {
        const std::uint32_t other = m_queryBuffer[index];
        if (other == slot || !Overlaps(m_bounds[slot], m_bounds[other])) {
          continue;
        }
        const CollisionResponse response = EvaluatePair(slot, other);
        if (response != CollisionResponse::Ignore) {
          ProcessPair(slot, other, response);
        }
      }
    }
  }
}

void zorynth::physics::PhysicsScene::RebuildDynamicGrid() {
  m_dynamicGrid.Clear();
  for (int index = 0; index < m_movableCount; index++) {
    const std::uint32_t slot = m_movableSlots[index];
    if (IsSimulated(slot) && !m_isBullet[slot]) {
      m_dynamicGrid.Insert(slot, m_bounds[slot]);
    }
  }
}

void zorynth::physics::PhysicsScene::CollectPairs() {
  m_pairCount = 0;
  for (int index = 0; index < m_movableCount; index++) {
    const std::uint32_t slot = m_movableSlots[index];
    if (!IsSimulated(slot)) {
      continue;
    }
    SpatialGrid *grids[] = {&m_dynamicGrid, &m_staticGrid};
    for (SpatialGrid *grid : grids) {
      const int candidateCount = grid->Query(m_bounds[slot], m_queryBuffer,
                                             static_cast<int>(MaxBodies));
      for (int candidate = 0; candidate < candidateCount; candidate++) {
        const std::uint32_t other = m_queryBuffer[candidate];
        // Une paire mobile/mobile est vue depuis ses deux bodies : on ne la
        // garde que depuis le plus petit slot.
        const bool isMovablePair = grid == &m_dynamicGrid;
        if ((isMovablePair && other <= slot) ||
            !Overlaps(m_bounds[slot], m_bounds[other])) {
          continue;
        }
        const CollisionResponse response = EvaluatePair(slot, other);
        if (response == CollisionResponse::Ignore) {
          continue;
        }
        if (m_pairCount >= static_cast<int>(MaxPairs)) {
          ReportError("PhysicsScene: candidate pair capacity exceeded");
        }
        m_pairs[m_pairCount] = {slot, other, response};
        m_pairCount++;
      }
    }
  }
  m_stats.CandidatePairCount = m_pairCount;
}

void zorynth::physics::PhysicsScene::SolveContacts() {
  for (int iteration = 0; iteration < m_settings.SolverIterations;
       iteration++) {
    bool hasBlockingContact = false;
    for (int index = 0; index < m_pairCount; index++) {
      const CandidatePair &pair = m_pairs[index];
      const bool isOverlap = pair.Response == CollisionResponse::Overlap;
      if ((iteration > 0 && isOverlap) ||
          !Overlaps(m_bounds[pair.SlotA], m_bounds[pair.SlotB])) {
        continue;
      }
      if (ProcessPair(pair.SlotA, pair.SlotB, pair.Response) && !isOverlap) {
        hasBlockingContact = true;
      }
    }
    if (!hasBlockingContact) {
      return;
    }
  }
}

bool zorynth::physics::PhysicsScene::ProcessPair(std::uint32_t slotA,
                                                 std::uint32_t slotB,
                                                 CollisionResponse response) {
  const Manifold contact = Collide(m_worldShapes[slotA], m_worldShapes[slotB]);
  if (!contact.IsColliding) {
    return false;
  }
  RecordContact(slotA, slotB, response, contact);
  if (response == CollisionResponse::Block) {
    ResolveBlock(slotA, slotB, contact);
  }
  return true;
}

// Seule la pénétration au-delà du slop est corrigée : les bodies restent en
// léger contact, ce qui stabilise les piles et les événements Hit.
void zorynth::physics::PhysicsScene::ResolveBlock(std::uint32_t slotA,
                                                  std::uint32_t slotB,
                                                  const Manifold &contact) {
  const float correction = contact.Depth - m_settings.Slop;
  if (correction <= 0.f) {
    return;
  }
  const sf::Vector2f normal = contact.Normal;
  const bool isMovableA = IsSimulated(slotA);
  const bool isMovableB = IsSimulated(slotB);

  if (isMovableA && isMovableB) {
    const float totalWeight = m_weights[slotA] + m_weights[slotB];
    const float shareA = m_weights[slotB] / totalWeight;
    MoveBody(slotA, -normal * (correction * shareA));
    MoveBody(slotB, normal * (correction * (1.f - shareA)));
    return;
  }
  if (isMovableA) {
    MoveBody(slotA, -normal * correction);
    const float speedTowardB = m_effectiveVelocities[slotA].dot(normal);
    if (speedTowardB > 0.f) {
      m_effectiveVelocities[slotA] -= normal * speedTowardB;
    }
    return;
  }
  if (isMovableB) {
    MoveBody(slotB, normal * correction);
    const float speedTowardA = m_effectiveVelocities[slotB].dot(normal);
    if (speedTowardA < 0.f) {
      m_effectiveVelocities[slotB] -= normal * speedTowardA;
    }
  }
}

void zorynth::physics::PhysicsScene::MoveBody(std::uint32_t slot,
                                              sf::Vector2f offset) {
  m_positions[slot] += offset;
  UpdateWorldShape(slot);
}

void zorynth::physics::PhysicsScene::RecordContact(std::uint32_t slotA,
                                                   std::uint32_t slotB,
                                                   CollisionResponse response,
                                                   const Manifold &contact) {
  bool isNew = false;
  ContactRecord &record = m_currentContacts->FindOrInsert(
      ContactTable::MakeKey(slotA, slotB), isNew);
  if (!isNew) {
    return;
  }
  record.SlotA = slotA;
  record.SlotB = slotB;
  record.Response = response;
  record.Contact = contact;
  record.RelativeVelocity =
      m_effectiveVelocities[slotB] - m_effectiveVelocities[slotA];
}

void zorynth::physics::PhysicsScene::DiffContacts() {
  ContactTable &previous = *m_previousContacts;
  ContactTable &current = *m_currentContacts;

  for (int index = 0; index < current.GetSlotCount(); index++) {
    if (current.IsUsed(index)) {
      ContactRecord &record = current.GetRecord(index);
      record.IsReported = record.Response == CollisionResponse::Block ||
                          WantsOverlapEvents(record.SlotA, record.SlotB);
    }
  }

  // Une paire dont la réponse change (Block <-> Overlap) est traitée comme
  // une fin suivie d'un début.
  for (int index = 0; index < previous.GetSlotCount(); index++) {
    if (!previous.IsUsed(index)) {
      continue;
    }
    const ContactRecord &record = previous.GetRecord(index);
    const ContactRecord *now = current.Find(record.Key);
    const bool isStillReported = now != nullptr &&
                                 now->Response == record.Response &&
                                 now->IsReported;
    if (!record.IsReported || isStillReported) {
      continue;
    }
    PushContactEvent(record.Response == CollisionResponse::Block
                         ? ContactEventType::HitEnd
                         : ContactEventType::OverlapEnd,
                     record);
  }

  for (int index = 0; index < current.GetSlotCount(); index++) {
    if (!current.IsUsed(index)) {
      continue;
    }
    const ContactRecord &record = current.GetRecord(index);
    if (!record.IsReported) {
      continue;
    }
    const ContactRecord *before = previous.Find(record.Key);
    const bool wasReported = before != nullptr &&
                             before->Response == record.Response &&
                             before->IsReported;
    const bool isBlock = record.Response == CollisionResponse::Block;
    if (!wasReported) {
      PushContactEvent(isBlock ? ContactEventType::HitBegin
                               : ContactEventType::OverlapBegin,
                       record);
    } else if (!isBlock && (m_generateStayEvents[record.SlotA] ||
                            m_generateStayEvents[record.SlotB])) {
      PushContactEvent(ContactEventType::OverlapStay, record);
    }
  }
}

void zorynth::physics::PhysicsScene::RefreshContactFlags() {
  for (std::size_t slot = 0; slot < MaxBodies; slot++) {
    m_isInContact[slot] = false;
  }
  const ContactTable &contacts = *m_previousContacts;
  for (int index = 0; index < contacts.GetSlotCount(); index++) {
    if (contacts.IsUsed(index)) {
      m_isInContact[contacts.GetRecord(index).SlotA] = true;
      m_isInContact[contacts.GetRecord(index).SlotB] = true;
    }
  }
}
