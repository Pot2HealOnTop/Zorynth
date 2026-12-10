#ifndef __SIDE_ANIMATOR_COMPONENT
#define __SIDE_ANIMATOR_COMPONENT

#include "assets/Animation.h"
#include "assets/AssetHandle.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class AnimationComponent;
class MovementComponent;
class Transform;

class SideAnimatorComponent : public Component {
public:
  enum Side { Right, Left, SideCount };

  explicit SideAnimatorComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetIdleAnimation(Side side,
                        const AssetHandle<AnimationAsset> &animation);
  void SetWalkAnimation(Side side,
                        const AssetHandle<AnimationAsset> &animation);

  void SetMovement(Handle<MovementComponent> movement);
  Handle<MovementComponent> GetMovement() { return m_movement; }
  Handle<const MovementComponent> GetMovement() const { return m_movement; }

  void SetAnimation(Handle<AnimationComponent> animation);
  Handle<AnimationComponent> GetAnimation() { return m_animation; }
  Handle<const AnimationComponent> GetAnimation() const { return m_animation; }

  void SetFacingTarget(bool isFacingTarget) {
    m_isFacingTarget = isFacingTarget;
  }
  bool IsFacingTarget() const { return m_isFacingTarget; }
  void SetTarget(Handle<const Transform> target) { m_target = target; }
  Handle<const Transform> GetTarget() const { return m_target; }

  Side GetSide() const { return m_side; }

private:
  void UpdateSide(sf::Vector2f velocity);
  bool FaceTarget();

  Handle<MovementComponent> m_movement;
  Handle<AnimationComponent> m_animation;
  AssetHandle<AnimationAsset> m_idleAnimations[SideCount]{};
  AssetHandle<AnimationAsset> m_walkAnimations[SideCount]{};
  Side m_side = Right;
  bool m_isFacingTarget = false;
  Handle<const Transform> m_target;
};
} // namespace zorynth

#endif // __SIDE_ANIMATOR_COMPONENT
