#ifndef __KNIGHT_ANIMATOR_COMPONENT
#define __KNIGHT_ANIMATOR_COMPONENT

#include "assets/Animation.h"
#include "assets/AssetHandle.h"
#include "assets/TextureAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class AnimationComponent;
class MovementComponent;

class KnightAnimatorComponent : public Component {
public:
  explicit KnightAnimatorComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;

  void SetTexture(const AssetHandle<TextureAsset> &texture);

  void SetMovement(Handle<MovementComponent> movement);
  Handle<MovementComponent> GetMovement() { return m_movement; }
  Handle<const MovementComponent> GetMovement() const { return m_movement; }

  void SetAnimation(Handle<AnimationComponent> animation);
  Handle<AnimationComponent> GetAnimation() { return m_animation; }
  Handle<const AnimationComponent> GetAnimation() const { return m_animation; }

private:
  enum Facing { Front, Back, Right, Left, FacingCount };

  static Facing FacingOf(sf::Vector2f velocity);

  Handle<MovementComponent> m_movement;
  Handle<AnimationComponent> m_animation;
  Animation m_idleAnimations[FacingCount]{};
  Animation m_walkAnimations[FacingCount]{};
  Facing m_facing = Front;
};
} // namespace zorynth

#endif // __KNIGHT_ANIMATOR_COMPONENT
