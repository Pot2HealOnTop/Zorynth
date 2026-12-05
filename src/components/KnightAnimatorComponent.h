#ifndef __KNIGHT_ANIMATOR_COMPONENT
#define __KNIGHT_ANIMATOR_COMPONENT

#include "assets/Animation.h"
#include "assets/AssetHandle.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class AnimationComponent;
class MovementComponent;

class KnightAnimatorComponent : public Component {
public:
  enum Facing { Front, Back, Right, Left, FacingCount };

  explicit KnightAnimatorComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetIdleAnimation(Facing facing,
                        const AssetHandle<AnimationAsset> &animation);
  void SetWalkAnimation(Facing facing,
                        const AssetHandle<AnimationAsset> &animation);

  void SetMovement(Handle<MovementComponent> movement);
  Handle<MovementComponent> GetMovement() { return m_movement; }
  Handle<const MovementComponent> GetMovement() const { return m_movement; }

  void SetAnimation(Handle<AnimationComponent> animation);
  Handle<AnimationComponent> GetAnimation() { return m_animation; }
  Handle<const AnimationComponent> GetAnimation() const { return m_animation; }

private:
  static Facing FacingOf(sf::Vector2f velocity);

  Handle<MovementComponent> m_movement;
  Handle<AnimationComponent> m_animation;
  AssetHandle<AnimationAsset> m_idleAnimations[FacingCount]{};
  AssetHandle<AnimationAsset> m_walkAnimations[FacingCount]{};
  Facing m_facing = Front;
};
} // namespace zorynth

#endif // __KNIGHT_ANIMATOR_COMPONENT
