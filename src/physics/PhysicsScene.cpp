#include "physics/PhysicsScene.h"
#include "physics/PhysicsError.h"

static_assert(zorynth::physics::PhysicsScene::MaxBodies ==
                  zorynth::physics::SpatialGrid::MaxItems,
              "SpatialGrid must be able to index every body slot");

namespace {
constexpr std::uint32_t NoFreeSlot = zorynth::physics::BodyId::InvalidIndex;
constexpr std::uint32_t FirstGeneration = 1;
} // namespace

zorynth::physics::PhysicsScene::PhysicsScene() {
  for (std::size_t slot = 0; slot < MaxBodies; slot++) {
    m_generations[slot] = FirstGeneration;
    m_nextFreeSlot[slot] = static_cast<std::uint32_t>(slot + 1);
  }
  m_nextFreeSlot[MaxBodies - 1] = NoFreeSlot;
  m_staticGrid.SetCellSize(m_settings.CellSize);
  m_dynamicGrid.SetCellSize(m_settings.CellSize);
  m_contactTables[0].Clear();
  m_contactTables[1].Clear();
}

zorynth::physics::BodyId
zorynth::physics::PhysicsScene::CreateBody(const BodyDesc &desc) {
  CheckNotStepping();
  if (!HasValidDimensions(desc.LocalShape)) {
    ReportError("PhysicsScene::CreateBody: negative shape dimension");
  }
  if (desc.Weight <= 0.f) {
    ReportError("PhysicsScene::CreateBody: weight must be positive");
  }
  const bool isMovable = desc.BodyMobility == Mobility::Movable;
  if (isMovable && m_movableCount >= static_cast<int>(MaxMovableBodies)) {
    ReportError("PhysicsScene::CreateBody: movable body capacity exceeded");
  }
  if (!isMovable && m_staticCount >= static_cast<int>(MaxStaticBodies)) {
    ReportError("PhysicsScene::CreateBody: static body capacity exceeded");
  }
  if (m_firstFreeSlot == NoFreeSlot) {
    ReportError("PhysicsScene::CreateBody: no free body slot");
  }

  const std::uint32_t slot = m_firstFreeSlot;
  m_firstFreeSlot = m_nextFreeSlot[slot];
  m_nextFreeSlot[slot] = NoFreeSlot;

  m_isAlive[slot] = true;
  m_mobilities[slot] = desc.BodyMobility;
  m_localShapes[slot] = desc.LocalShape;
  m_positions[slot] = desc.Position;
  m_rotations[slot] = desc.Rotation;
  m_desiredVelocities[slot] = {};
  m_effectiveVelocities[slot] = {};
  m_profiles[slot] = desc.Profile;
  m_weights[slot] = desc.Weight;
  m_userData[slot] = desc.UserData;
  m_isTrigger[slot] = desc.IsTrigger;
  m_isEnabled[slot] = desc.IsEnabled;
  m_isSleeping[slot] = false;
  m_isBullet[slot] = desc.IsBullet;
  m_generateOverlapEvents[slot] = desc.GenerateOverlapEvents;
  m_generateStayEvents[slot] = desc.GenerateStayEvents;
  m_isInContact[slot] = false;

  UpdateWorldShape(slot);
  AddToMobilityList(slot);
  MarkStaticGridDirtyIfStatic(slot);
  return MakeBodyId(slot);
}

void zorynth::physics::PhysicsScene::DestroyBody(BodyId body) {
  CheckNotStepping();
  const std::uint32_t slot = ResolveSlot(body);
  EndContactsOf(slot);
  RemoveFromMobilityList(slot);
  MarkStaticGridDirtyIfStatic(slot);

  m_isAlive[slot] = false;
  m_isInContact[slot] = false;
  m_generations[slot]++;
  m_nextFreeSlot[slot] = m_firstFreeSlot;
  m_firstFreeSlot = slot;
}

bool zorynth::physics::PhysicsScene::IsValid(BodyId body) const {
  return body.Index < MaxBodies && m_isAlive[body.Index] &&
         m_generations[body.Index] == body.Generation;
}

int zorynth::physics::PhysicsScene::GetBodyCount() const {
  return m_movableCount + m_staticCount;
}

void zorynth::physics::PhysicsScene::SetTransform(BodyId body,
                                                  sf::Vector2f position,
                                                  sf::Angle rotation) {
  const std::uint32_t slot = ResolveSlot(body);
  m_positions[slot] = position;
  m_rotations[slot] = rotation;
  UpdateWorldShape(slot);
  MarkStaticGridDirtyIfStatic(slot);
}

sf::Vector2f zorynth::physics::PhysicsScene::GetPosition(BodyId body) const {
  return m_positions[ResolveSlot(body)];
}

sf::Angle zorynth::physics::PhysicsScene::GetRotation(BodyId body) const {
  return m_rotations[ResolveSlot(body)];
}

void zorynth::physics::PhysicsScene::SetDesiredVelocity(
    BodyId body, sf::Vector2f velocity) {
  m_desiredVelocities[ResolveSlot(body)] = velocity;
}

sf::Vector2f
zorynth::physics::PhysicsScene::GetDesiredVelocity(BodyId body) const {
  return m_desiredVelocities[ResolveSlot(body)];
}

sf::Vector2f
zorynth::physics::PhysicsScene::GetEffectiveVelocity(BodyId body) const {
  return m_effectiveVelocities[ResolveSlot(body)];
}

void zorynth::physics::PhysicsScene::SetShape(BodyId body,
                                              const Shape &localShape) {
  const std::uint32_t slot = ResolveSlot(body);
  if (!HasValidDimensions(localShape)) {
    ReportError("PhysicsScene::SetShape: negative shape dimension");
  }
  m_localShapes[slot] = localShape;
  UpdateWorldShape(slot);
  MarkStaticGridDirtyIfStatic(slot);
}

const zorynth::physics::Shape &
zorynth::physics::PhysicsScene::GetLocalShape(BodyId body) const {
  return m_localShapes[ResolveSlot(body)];
}

const zorynth::physics::Shape &
zorynth::physics::PhysicsScene::GetWorldShape(BodyId body) const {
  return m_worldShapes[ResolveSlot(body)];
}

const zorynth::physics::Aabb &
zorynth::physics::PhysicsScene::GetBounds(BodyId body) const {
  return m_bounds[ResolveSlot(body)];
}

zorynth::physics::Mobility
zorynth::physics::PhysicsScene::GetMobility(BodyId body) const {
  return m_mobilities[ResolveSlot(body)];
}

void zorynth::physics::PhysicsScene::SetTrigger(BodyId body, bool isTrigger) {
  m_isTrigger[ResolveSlot(body)] = isTrigger;
}

bool zorynth::physics::PhysicsScene::IsTrigger(BodyId body) const {
  return m_isTrigger[ResolveSlot(body)];
}

void zorynth::physics::PhysicsScene::SetProfile(
    BodyId body, const CollisionProfile &profile) {
  m_profiles[ResolveSlot(body)] = profile;
}

void zorynth::physics::PhysicsScene::SetChannel(BodyId body,
                                                CollisionChannel channel) {
  m_profiles[ResolveSlot(body)].Channel = channel;
}

void zorynth::physics::PhysicsScene::SetResponse(BodyId body,
                                                 CollisionChannel channel,
                                                 CollisionResponse response) {
  zorynth::physics::SetResponse(m_profiles[ResolveSlot(body)].Responses, channel,
                       response);
}

const zorynth::physics::CollisionProfile &
zorynth::physics::PhysicsScene::GetProfile(BodyId body) const {
  return m_profiles[ResolveSlot(body)];
}

void zorynth::physics::PhysicsScene::SetWeight(BodyId body, float weight) {
  if (weight <= 0.f) {
    ReportError("PhysicsScene::SetWeight: weight must be positive");
  }
  m_weights[ResolveSlot(body)] = weight;
}

float zorynth::physics::PhysicsScene::GetWeight(BodyId body) const {
  return m_weights[ResolveSlot(body)];
}

void zorynth::physics::PhysicsScene::SetEnabled(BodyId body, bool isEnabled) {
  CheckNotStepping();
  const std::uint32_t slot = ResolveSlot(body);
  if (m_isEnabled[slot] == isEnabled) {
    return;
  }
  if (!isEnabled) {
    EndContactsOf(slot);
  }
  m_isEnabled[slot] = isEnabled;
  m_isSleeping[slot] = false;
  MarkStaticGridDirtyIfStatic(slot);
}

bool zorynth::physics::PhysicsScene::IsEnabled(BodyId body) const {
  return m_isEnabled[ResolveSlot(body)];
}

void zorynth::physics::PhysicsScene::SetBullet(BodyId body, bool isBullet) {
  m_isBullet[ResolveSlot(body)] = isBullet;
}

void zorynth::physics::PhysicsScene::SetGenerateOverlapEvents(BodyId body,
                                                              bool generate) {
  m_generateOverlapEvents[ResolveSlot(body)] = generate;
}

void zorynth::physics::PhysicsScene::SetGenerateStayEvents(BodyId body,
                                                           bool generate) {
  m_generateStayEvents[ResolveSlot(body)] = generate;
}

void zorynth::physics::PhysicsScene::SetUserData(BodyId body,
                                                 std::uint64_t userData) {
  m_userData[ResolveSlot(body)] = userData;
}

std::uint64_t zorynth::physics::PhysicsScene::GetUserData(BodyId body) const {
  return m_userData[ResolveSlot(body)];
}

bool zorynth::physics::PhysicsScene::IsSleeping(BodyId body) const {
  return m_isSleeping[ResolveSlot(body)];
}

void zorynth::physics::PhysicsScene::SetActiveRegion(const Aabb &region) {
  m_activeRegion = region;
  m_hasActiveRegion = true;
}

void zorynth::physics::PhysicsScene::ClearActiveRegion() {
  m_hasActiveRegion = false;
}

const zorynth::physics::ContactEvent &
zorynth::physics::PhysicsScene::GetEvent(int index) const {
  if (index < 0 || index >= m_eventCount) {
    ReportError("PhysicsScene::GetEvent: index out of range");
  }
  return m_events[index];
}

void zorynth::physics::PhysicsScene::SetSettings(const Settings &settings) {
  CheckNotStepping();
  if (settings.FixedDelta <= 0.f || settings.MaxSubSteps < 1 ||
      settings.CellSize <= 0.f || settings.SolverIterations < 1 ||
      settings.Slop < 0.f || settings.WakeMargin < 0.f ||
      settings.SleepMargin < settings.WakeMargin ||
      settings.MaxBulletSubSteps < 1) {
    ReportError("PhysicsScene::SetSettings: invalid settings");
  }
  if (settings.CellSize != m_settings.CellSize) {
    m_staticGrid.SetCellSize(settings.CellSize);
    m_dynamicGrid.SetCellSize(settings.CellSize);
    m_isStaticGridDirty = true;
  }
  m_settings = settings;
}

std::uint32_t zorynth::physics::PhysicsScene::ResolveSlot(BodyId body) const {
  if (!IsValid(body)) {
    ReportError("PhysicsScene: invalid body id");
  }
  return body.Index;
}

zorynth::physics::BodyId
zorynth::physics::PhysicsScene::MakeBodyId(std::uint32_t slot) const {
  return {slot, m_generations[slot]};
}

bool zorynth::physics::PhysicsScene::IsMovable(std::uint32_t slot) const {
  return m_mobilities[slot] == Mobility::Movable;
}

bool zorynth::physics::PhysicsScene::IsSimulated(std::uint32_t slot) const {
  return m_isAlive[slot] && m_isEnabled[slot] && IsMovable(slot) &&
         !m_isSleeping[slot];
}

void zorynth::physics::PhysicsScene::UpdateWorldShape(std::uint32_t slot) {
  m_worldShapes[slot] =
      ToWorld(m_localShapes[slot], m_positions[slot], m_rotations[slot]);
  m_bounds[slot] = ComputeAabb(m_worldShapes[slot]);
}

void zorynth::physics::PhysicsScene::MarkStaticGridDirtyIfStatic(
    std::uint32_t slot) {
  if (!IsMovable(slot)) {
    m_isStaticGridDirty = true;
  }
}

void zorynth::physics::PhysicsScene::AddToMobilityList(std::uint32_t slot) {
  if (IsMovable(slot)) {
    m_movableSlots[m_movableCount] = slot;
    m_listPositions[slot] = static_cast<std::uint32_t>(m_movableCount);
    m_movableCount++;
  } else {
    m_staticSlots[m_staticCount] = slot;
    m_listPositions[slot] = static_cast<std::uint32_t>(m_staticCount);
    m_staticCount++;
  }
}

void zorynth::physics::PhysicsScene::RemoveFromMobilityList(
    std::uint32_t slot) {
  std::uint32_t *slots = IsMovable(slot) ? m_movableSlots : m_staticSlots;
  int &count = IsMovable(slot) ? m_movableCount : m_staticCount;
  const std::uint32_t position = m_listPositions[slot];
  const std::uint32_t lastSlot = slots[count - 1];
  slots[position] = lastSlot;
  m_listPositions[lastSlot] = position;
  count--;
}

void zorynth::physics::PhysicsScene::PushEvent(const ContactEvent &event) {
  if (m_eventCount >= static_cast<int>(MaxEvents)) {
    ReportError("PhysicsScene: event buffer full, read the events then call "
                "ClearEvents");
  }
  m_events[m_eventCount] = event;
  m_eventCount++;
}

void zorynth::physics::PhysicsScene::PushBodyEvent(ContactEventType type,
                                                   std::uint32_t slot) {
  ContactEvent event{};
  event.Type = type;
  event.BodyA = MakeBodyId(slot);
  event.UserDataA = m_userData[slot];
  PushEvent(event);
}

void zorynth::physics::PhysicsScene::PushContactEvent(
    ContactEventType type, const ContactRecord &record) {
  ContactEvent event{};
  event.Type = type;
  event.BodyA = MakeBodyId(record.SlotA);
  event.BodyB = MakeBodyId(record.SlotB);
  event.UserDataA = m_userData[record.SlotA];
  event.UserDataB = m_userData[record.SlotB];
  event.Normal = record.Contact.Normal;
  event.Depth = record.Contact.Depth;
  event.Point = record.Contact.Point;
  event.RelativeVelocity = record.RelativeVelocity;
  PushEvent(event);
}

void zorynth::physics::PhysicsScene::EndContactsOf(std::uint32_t slot) {
  ContactTable &contacts = *m_previousContacts;
  for (int index = 0; index < contacts.GetSlotCount(); index++) {
    if (!contacts.IsUsed(index)) {
      continue;
    }
    const ContactRecord record = contacts.GetRecord(index);
    if (record.SlotA != slot && record.SlotB != slot) {
      continue;
    }
    if (record.IsReported) {
      PushContactEvent(record.Response == CollisionResponse::Block
                           ? ContactEventType::HitEnd
                           : ContactEventType::OverlapEnd,
                       record);
    }
    contacts.Remove(record.Key);
  }
  RefreshContactFlags();
}

zorynth::physics::CollisionResponse
zorynth::physics::PhysicsScene::EvaluatePair(std::uint32_t slotA,
                                             std::uint32_t slotB) const {
  return EvaluateResponse(m_profiles[slotA].Channel, m_profiles[slotA].Responses,
                          m_isTrigger[slotA], m_profiles[slotB].Channel,
                          m_profiles[slotB].Responses, m_isTrigger[slotB]);
}

bool zorynth::physics::PhysicsScene::WantsOverlapEvents(
    std::uint32_t slotA, std::uint32_t slotB) const {
  return m_generateOverlapEvents[slotA] && m_generateOverlapEvents[slotB];
}

void zorynth::physics::PhysicsScene::CheckNotStepping() const {
  if (m_isStepping) {
    ReportError("PhysicsScene: operation forbidden during Step");
  }
}
