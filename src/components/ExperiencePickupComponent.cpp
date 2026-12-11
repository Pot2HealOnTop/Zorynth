#include "components/ExperiencePickupComponent.h"
#include "audio/SoundManager.h"
#include "components/ColliderComponent.h"
#include "components/ExperienceComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"
#include "core/World.h"
#include <cstddef>

namespace {
bool IsActivePickup(
    zorynth::Handle<zorynth::Entity> entity,
    zorynth::Handle<zorynth::ExperiencePickupComponent> &pickup) {
  if (!entity.IsValid() || entity.Get().GetWorld().IsPendingDestroy(entity)) {
    return false;
  }
  pickup = entity.Get().GetComponent<zorynth::ExperiencePickupComponent>();
  return pickup.IsValid() && !pickup.Get().IsCollected();
}

int CountActivePickups(zorynth::World &world) {
  int count = 0;
  zorynth::Handle<zorynth::ExperiencePickupComponent> pickup;
  for (std::size_t index = 0; index < world.GetEntityCount(); index++) {
    if (IsActivePickup(world.GetEntity(index), pickup)) {
      count++;
    }
  }
  return count;
}

zorynth::Handle<zorynth::ExperiencePickupComponent>
FindOldestActivePickup(zorynth::World &world) {
  zorynth::Handle<zorynth::ExperiencePickupComponent> pickup;
  for (std::size_t index = 0; index < world.GetEntityCount(); index++) {
    if (IsActivePickup(world.GetEntity(index), pickup)) {
      return pickup;
    }
  }
  return {};
}
} // namespace

REGISTER_COMPONENT(ExperiencePickupComponent);

zorynth::ExperiencePickupComponent::ExperiencePickupComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ExperiencePickupComponent::SetCollider(
    Handle<ColliderComponent> collider) {
  if (collider.IsValid() && collider.Get().GetOwner() != GetOwner()) {
    Fatal("ExperiencePickupComponent::SetCollider: collider owned by another "
          "entity");
  }
  m_collider = collider;
}

void zorynth::ExperiencePickupComponent::SetAmount(int amount) {
  if (amount <= 0) {
    Fatal("ExperiencePickupComponent::SetAmount: amount must be positive");
  }
  m_amount = amount;
}

void zorynth::ExperiencePickupComponent::AddAmount(int amount) {
  SetAmount(m_amount + amount);
}

void zorynth::ExperiencePickupComponent::SetMaxCount(int maxCount) {
  if (maxCount < 0) {
    Fatal("ExperiencePickupComponent::SetMaxCount: negative max count");
  }
  m_maxCount = maxCount;
}

void zorynth::ExperiencePickupComponent::Initialize(
    const GameContext &context) {
  m_sounds = &context.Sounds;
  context.Physics.Subscribe(m_collider, HandleOf(*this));
  MergeIntoOldestIfFull();
}

void zorynth::ExperiencePickupComponent::MergeIntoOldestIfFull() {
  World &world = GetOwner().Get().GetWorld();
  if (m_maxCount == 0 || CountActivePickups(world) < m_maxCount) {
    return;
  }
  const Handle<ExperiencePickupComponent> oldest =
      FindOldestActivePickup(world);
  if (!oldest.IsValid()) {
    return;
  }
  oldest.Get().AddAmount(m_amount);
  m_isCollected = true;
  GetOwner().Get().Destroy();
}

void zorynth::ExperiencePickupComponent::Update(const GameContext &) {}

void zorynth::ExperiencePickupComponent::CleanUp(const GameContext &context) {
  context.Physics.Unsubscribe(m_collider, HandleOf(*this));
}

void zorynth::ExperiencePickupComponent::OnBeginOverlap(
    const CollisionEvent &event) {
  if (m_isCollected || !event.OtherEntity.IsValid()) {
    return;
  }
  Handle<ExperienceComponent> experience =
      event.OtherEntity.Get().GetComponent<ExperienceComponent>();
  if (!experience.IsValid()) {
    return;
  }
  experience.Get().AddExperience(m_amount);
  if (m_sounds != nullptr && m_sound.IsValid()) {
    m_sounds->Play(m_sound);
  }
  m_isCollected = true;
  GetOwner().Get().Destroy();
}

void zorynth::ExperiencePickupComponent::Describe(FieldVisitor &visitor) {
  Handle<ColliderComponent> collider = m_collider;
  visitor.Field("collider", collider);
  SetCollider(collider);
  int amount = m_amount;
  visitor.Field("amount", amount);
  SetAmount(amount);
  int maxCount = m_maxCount;
  visitor.Field("max_count", maxCount);
  SetMaxCount(maxCount);
  visitor.Field("sound", m_sound);
}
