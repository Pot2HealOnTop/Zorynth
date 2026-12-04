#ifndef __CLOSE_RANGE_ENNEMY
#define __CLOSE_RANGE_ENNEMY

#include "components/MoveTowardTargetComponent.h"
#include "components/CircleColliderComponent.h"
#include "components/ContactDamageComponent.h"
#include "components/HealthComponent.h"
#include "components/MovementComponent.h"
#include "components/SpriteComponent.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/Handle.h"

namespace zorynth {
class CloseRangeEnnemy : public Entity {
public:
  CloseRangeEnnemy(World &world, const AssetHandle<TextureAsset> &texture,
                   sf::Vector2f position);

  void SetTarget(Handle<const Transform> target);

protected:
  void Initialize_impl(const GameContext &context) override;
  void Update_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

private:
  OwningHandle<Transform> m_transform;
  OwningHandle<SpriteComponent> m_sprite;
  OwningHandle<MoveTowardTargetComponent> m_moveTowardTarget;
  OwningHandle<MovementComponent> m_movement;
  OwningHandle<CircleColliderComponent> m_collider;
  OwningHandle<ContactDamageComponent> m_contactDamage;
  OwningHandle<HealthComponent> m_health;
};
} // namespace zorynth

#endif // __CLOSE_RANGE_ENNEMY
