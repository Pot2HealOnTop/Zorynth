#ifndef __SPAWN_LINKED_ENTITY_COMPONENT
#define __SPAWN_LINKED_ENTITY_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class RandomGenerator;
class Transform;

struct LinkedEntityChoice {
  AssetHandle<EntityAsset> Entity;

  void Describe(FieldVisitor &visitor);
};

class SpawnLinkedEntityComponent : public Component {
public:
  static constexpr int MaxChoices = 8;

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
  const AssetHandle<EntityAsset> &PickEntity(RandomGenerator &random) const;

  AssetHandle<EntityAsset> m_entity;
  Handle<Transform> m_parent;
  Handle<Entity> m_linked;
  LinkedEntityChoice m_choices[MaxChoices]{};
  int m_choiceCount = 0;
};
} // namespace zorynth

#endif // __SPAWN_LINKED_ENTITY_COMPONENT
