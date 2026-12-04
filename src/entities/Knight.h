#ifndef __KNIGHT
#define __KNIGHT

#include "components/CircleColliderComponent.h"
#include "components/HealthComponent.h"
#include "components/MovementComponent.h"
#include "components/PlayerApplyMoveComponent.h"
#include "components/SpriteComponent.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/Handle.h"
#include "entities/Sword.h"

namespace zorynth {
class Knight : public Entity {
public:
  Knight(World &world, const sf::Texture &texture,
         const sf::Texture &swordTexture, sf::Vector2f position);
  Knight(World &world, const sf::Texture &&texture,
         const sf::Texture &swordTexture, sf::Vector2f position) = delete;
  Knight(World &world, const sf::Texture &texture,
         const sf::Texture &&swordTexture, sf::Vector2f position) = delete;

  Handle<Sword> GetSword() { return m_sword; }

protected:
  void Initialize_impl(const GameContext &context) override;
  void Update_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

private:
  const sf::Texture &m_swordTexture;
  OwningHandle<Transform> m_transform;
  OwningHandle<SpriteComponent> m_sprite;
  OwningHandle<PlayerApplyMoveComponent> m_playerApplyMove;
  OwningHandle<MovementComponent> m_movement;
  OwningHandle<CircleColliderComponent> m_collider;
  OwningHandle<HealthComponent> m_health;
  Handle<Sword> m_sword;
};
} // namespace zorynth

#endif // __KNIGHT
