#ifndef __WIZARD
#define __WIZARD

#include "components/AnimationComponent.h"
#include "components/CircleColliderComponent.h"
#include "components/HealthComponent.h"
#include "components/MovementComponent.h"
#include "components/PlayerApplyMoveComponent.h"
#include "core/Entity.h"
#include "components/SpriteComponent.h"
#include "components/Transform.h"

namespace zorynth {
class Wizard : public Entity {
public:
  Wizard(World &world, const AssetHandle<AnimationAsset> &walkRight,
         sf::Vector2f position);

protected:
  void Initialize_impl(const GameContext &context) override;
  void Update_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;


private:
  OwningHandle<Transform> m_transform;
  OwningHandle<SpriteComponent> m_sprite;
  OwningHandle<AnimationComponent> m_animation;
  OwningHandle<PlayerApplyMoveComponent> m_playerApplyMove;
  OwningHandle<MovementComponent> m_movement;
  OwningHandle<CircleColliderComponent> m_collider;
  OwningHandle<HealthComponent> m_health;
};
} // namespace zorynth

#endif // __WIZARD
