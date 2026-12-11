#include "components/SpawnLinkedEntityComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/RandomGenerator.h"
#include "core/World.h"

REGISTER_COMPONENT(SpawnLinkedEntityComponent);

zorynth::SpawnLinkedEntityComponent::SpawnLinkedEntityComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::LinkedEntityChoice::Describe(FieldVisitor &visitor) {
  visitor.Field("entity", Entity);
}

void zorynth::SpawnLinkedEntityComponent::Initialize(
    const GameContext &context) {
  const AssetHandle<EntityAsset> &entity = PickEntity(context.Random);
  if (!entity.IsValid()) {
    return;
  }
  m_linked = GetOwner().Get().GetWorld().Spawn(entity);
  AttachToParent();
}

void zorynth::SpawnLinkedEntityComponent::Update(const GameContext &) {}

void zorynth::SpawnLinkedEntityComponent::CleanUp(const GameContext &) {
  if (m_linked.IsValid()) {
    m_linked.Get().Destroy();
  }
  m_linked.Reset();
}

void zorynth::SpawnLinkedEntityComponent::Describe(FieldVisitor &visitor) {
  visitor.Field("entity", m_entity);
  visitor.Field("random_entities", m_choices, m_choiceCount);
  Handle<Transform> parent = m_parent;
  visitor.Field("parent", parent);
  SetParent(parent);
}

void zorynth::SpawnLinkedEntityComponent::SetParent(Handle<Transform> parent) {
  if (parent.IsValid() && parent.Get().GetOwner() != GetOwner()) {
    Fatal("SpawnLinkedEntityComponent::SetParent: parent owned by another "
          "entity");
  }
  m_parent = parent;
}

const zorynth::AssetHandle<zorynth::EntityAsset> &
zorynth::SpawnLinkedEntityComponent::PickEntity(RandomGenerator &random) const {
  if (m_choiceCount == 0) {
    return m_entity;
  }
  return m_choices[random.NextInt(0, m_choiceCount - 1)].Entity;
}

void zorynth::SpawnLinkedEntityComponent::AttachToParent() {
  if (!m_parent.IsValid()) {
    return;
  }
  const Handle<Transform> transform = m_linked.Get().GetComponent<Transform>();
  if (!transform.IsValid()) {
    Fatal("SpawnLinkedEntityComponent::AttachToParent: the linked entity has "
          "no transform to attach");
  }
  transform.Get().SetParent(m_parent, false);
}
