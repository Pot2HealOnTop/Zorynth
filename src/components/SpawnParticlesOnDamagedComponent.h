#ifndef __SPAWN_PARTICLES_ON_DAMAGED_COMPONENT
#define __SPAWN_PARTICLES_ON_DAMAGED_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"

namespace zorynth {
class Transform;

class SpawnParticlesOnDamagedComponent : public Component,
                                         public IHealthListener {
public:
  explicit SpawnParticlesOnDamagedComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDamaged(Handle<HealthComponent> health,
                 const DamageEvent &event) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  Handle<const HealthComponent> GetHealth() const { return m_health; }

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  Handle<const Transform> GetTransform() const { return m_transform; }

  void SetEntity(const AssetHandle<EntityAsset> &entity) { m_entity = entity; }
  const AssetHandle<EntityAsset> &GetEntity() const { return m_entity; }

private:
  Handle<HealthComponent> m_health;
  Handle<Transform> m_transform;
  AssetHandle<EntityAsset> m_entity;
};
} // namespace zorynth

#endif // __SPAWN_PARTICLES_ON_DAMAGED_COMPONENT
