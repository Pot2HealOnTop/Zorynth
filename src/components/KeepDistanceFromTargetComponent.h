#ifndef __KEEP_DISTANCE_FROM_TARGET_COMPONENT
#define __KEEP_DISTANCE_FROM_TARGET_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class MovementComponent;
class Transform;

class KeepDistanceFromTargetComponent : public Component {
public:
  explicit KeepDistanceFromTargetComponent(Handle<Entity> owner);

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

  void SetDistanceRange(float minDistance, float maxDistance);
  float GetMinDistance() const { return m_minDistance; }
  float GetMaxDistance() const { return m_maxDistance; }

private:
  Handle<MovementComponent> m_movement;
  Handle<const Transform> m_target;
  float m_minDistance = 250.f;
  float m_maxDistance = 350.f;
};
} // namespace zorynth

#endif // __KEEP_DISTANCE_FROM_TARGET_COMPONENT
