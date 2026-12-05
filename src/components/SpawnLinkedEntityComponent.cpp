#include "components/SpawnLinkedEntityComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"

namespace {
const zorynth::ComponentRegistration<zorynth::SpawnLinkedEntityComponent>
    Registration("SpawnLinkedEntityComponent");
} // namespace

zorynth::SpawnLinkedEntityComponent::SpawnLinkedEntityComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SpawnLinkedEntityComponent::Initialize(const GameContext &) {
  if (!m_entity.IsValid()) {
    return;
  }
  m_linked = GetOwner().Get().GetWorld().Spawn(m_entity);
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
