#ifndef __EXPERIENCE_PICKUP_COMPONENT
#define __EXPERIENCE_PICKUP_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/SoundAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/ICollisionListener.h"

namespace zorynth {
class ColliderComponent;
class SoundManager;

class ExperiencePickupComponent : public Component, public ICollisionListener {
public:
  explicit ExperiencePickupComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetCollider(Handle<ColliderComponent> collider);
  Handle<ColliderComponent> GetCollider() { return m_collider; }
  Handle<const ColliderComponent> GetCollider() const { return m_collider; }

  void SetAmount(int amount);
  int GetAmount() const { return m_amount; }

  void AddAmount(int amount);

  void SetMaxCount(int maxCount);
  int GetMaxCount() const { return m_maxCount; }

  bool IsCollected() const { return m_isCollected; }

  void OnBeginOverlap(const CollisionEvent &event) override;

private:
  void MergeIntoOldestIfFull();

  Handle<ColliderComponent> m_collider;
  int m_amount = 1;
  int m_maxCount = 0;
  bool m_isCollected = false;
  AssetHandle<SoundAsset> m_sound;
  SoundManager *m_sounds = nullptr;
};
} // namespace zorynth

#endif // __EXPERIENCE_PICKUP_COMPONENT
