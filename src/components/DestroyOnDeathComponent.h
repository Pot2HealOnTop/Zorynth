#ifndef __DESTROY_ON_DEATH_COMPONENT
#define __DESTROY_ON_DEATH_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"

namespace zorynth {
class ColliderComponent;

class DestroyOnDeathComponent : public Component, public IHealthListener {
public:
  explicit DestroyOnDeathComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDeath(Handle<HealthComponent> health) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  Handle<const HealthComponent> GetHealth() const { return m_health; }

  void SetCollider(Handle<ColliderComponent> collider);
  Handle<ColliderComponent> GetCollider() { return m_collider; }
  Handle<const ColliderComponent> GetCollider() const { return m_collider; }

private:
  Handle<HealthComponent> m_health;
  Handle<ColliderComponent> m_collider;
};
} // namespace zorynth

#endif // __DESTROY_ON_DEATH_COMPONENT
