#ifndef __KNIGHT
#define __KNIGHT

#include "assets/AssetHandle.h"
#include "assets/AssetManager.h"
#include "assets/ShaderAsset.h"
#include "assets/TextureAsset.h"
#include "components/AnimationComponent.h"
#include "components/CircleColliderComponent.h"
#include "components/DebugPaletteSwapComponent.h"
#include "components/HealthComponent.h"
#include "components/KnightAnimatorComponent.h"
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
  Knight(World &world, AssetManager &assets,
         const AssetHandle<TextureAsset> &texture,
         const AssetHandle<TextureAsset> &palette,
         const AssetHandle<ShaderAsset> &paletteShader,
         const AssetHandle<TextureAsset> &swordTexture, sf::Vector2f position);

  Handle<Sword> GetSword() { return m_sword; }

protected:
  void Initialize_impl(const GameContext &context) override;
  void Update_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

private:
  void SetAnimations(AssetManager &assets);

  AssetHandle<TextureAsset> m_swordTexture;
  AssetHandle<SwordStatsAsset> m_swordStats;
  OwningHandle<Transform> m_transform;
  OwningHandle<SpriteComponent> m_sprite;
  OwningHandle<AnimationComponent> m_animation;
  OwningHandle<PlayerApplyMoveComponent> m_playerApplyMove;
  OwningHandle<MovementComponent> m_movement;
  OwningHandle<KnightAnimatorComponent> m_animator;
  OwningHandle<CircleColliderComponent> m_collider;
  OwningHandle<HealthComponent> m_health;
  OwningHandle<DebugPaletteSwapComponent> m_debugPaletteSwap;
  Handle<Sword> m_sword;
};
} // namespace zorynth

#endif // __KNIGHT
