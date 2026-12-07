#ifndef __MOVE_TOWARD_TARGET_COMPONENT
#define __MOVE_TOWARD_TARGET_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class MovementComponent;
class Transform;

class MoveTowardTargetComponent : public Component {
public:
  static constexpr float DefaultAcceptanceRadius = 10.f;

  explicit MoveTowardTargetComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;
#ifdef ZORYNTH_DEBUG
  void DrawDebug(sf::RenderTarget &target) const override;
#endif

  void SetMovement(Handle<MovementComponent> movement);
  Handle<MovementComponent> GetMovement() { return m_movement; }
  Handle<const MovementComponent> GetMovement() const { return m_movement; }

  void SetTarget(Handle<const Transform> target);
  Handle<const Transform> GetTarget() const { return m_target; }

  void SetAcceptanceRadius(float acceptanceRadius);
  float GetAcceptanceRadius() const { return m_acceptanceRadius; }

private:
  Handle<MovementComponent> m_movement;
  Handle<const Transform> m_target;
  float m_acceptanceRadius = DefaultAcceptanceRadius;
};
} // namespace zorynth

#endif // __MOVE_TOWARD_TARGET_COMPONENT
