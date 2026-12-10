#ifndef __UPGRADE_DROP_PICKUP_COMPONENT
#define __UPGRADE_DROP_PICKUP_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/ICollisionListener.h"

namespace zorynth {
class ColliderComponent;

class UpgradeDropPickupComponent : public Component, public ICollisionListener {
public:
  explicit UpgradeDropPickupComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetCollider(Handle<ColliderComponent> collider);
  void OnBeginOverlap(const CollisionEvent &event) override;

private:
  Handle<ColliderComponent> m_collider;
  bool m_isCollected = false;
};
} // namespace zorynth

#endif // __UPGRADE_DROP_PICKUP_COMPONENT
