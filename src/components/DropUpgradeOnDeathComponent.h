#ifndef __DROP_UPGRADE_ON_DEATH_COMPONENT
#define __DROP_UPGRADE_ON_DEATH_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"

namespace zorynth {
class Transform;

class DropUpgradeOnDeathComponent : public Component, public IHealthListener {
public:
  explicit DropUpgradeOnDeathComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDeath(Handle<HealthComponent> health) override;

  void SetHealth(Handle<HealthComponent> health);
  void SetTransform(Handle<Transform> transform);

private:
  Handle<HealthComponent> m_health;
  Handle<Transform> m_transform;
};
} // namespace zorynth

#endif // __DROP_UPGRADE_ON_DEATH_COMPONENT
