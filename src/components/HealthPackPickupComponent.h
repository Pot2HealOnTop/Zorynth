#ifndef __HEALTH_PACK_PICKUP_COMPONENT
#define __HEALTH_PACK_PICKUP_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/SoundAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/ICollisionListener.h"

namespace zorynth {
class ColliderComponent;
class SoundManager;

class HealthPackPickupComponent : public Component, public ICollisionListener {
public:
  explicit HealthPackPickupComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetCollider(Handle<ColliderComponent> collider);
  void SetHealFraction(float fraction);

  void OnBeginOverlap(const CollisionEvent &event) override;

private:
  Handle<ColliderComponent> m_collider;
  float m_healFraction = 0.25f;
  bool m_isCollected = false;
  AssetHandle<SoundAsset> m_sound;
  SoundManager *m_sounds = nullptr;
};
} // namespace zorynth

#endif // __HEALTH_PACK_PICKUP_COMPONENT
