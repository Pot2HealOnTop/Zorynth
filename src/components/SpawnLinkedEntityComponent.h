#ifndef __SPAWN_LINKED_ENTITY_COMPONENT
#define __SPAWN_LINKED_ENTITY_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class Transform;

class SpawnLinkedEntityComponent : public Component {
public:
  explicit SpawnLinkedEntityComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetEntity(const AssetHandle<EntityAsset> &entity) { m_entity = entity; }
  const AssetHandle<EntityAsset> &GetEntity() const { return m_entity; }

  void SetParent(Handle<Transform> parent);
  Handle<Transform> GetParent() { return m_parent; }
  Handle<const Transform> GetParent() const { return m_parent; }

  Handle<Entity> GetLinkedEntity() { return m_linked; }
  Handle<const Entity> GetLinkedEntity() const { return m_linked; }

private:
  void AttachToParent();

  AssetHandle<EntityAsset> m_entity;
  Handle<Transform> m_parent;
  Handle<Entity> m_linked;
};
} // namespace zorynth

#endif // __SPAWN_LINKED_ENTITY_COMPONENT
