#ifndef __CAPSULE_COLLIDER_COMPONENT
#define __CAPSULE_COLLIDER_COMPONENT

#include "components/ColliderComponent.h"

namespace zorynth {
// Segment vertical dans le repère local (de -HalfLength à +HalfLength sur Y),
// tourné avec le Transform.
class CapsuleColliderComponent : public ColliderComponent {
public:
  CapsuleColliderComponent(Handle<Entity> owner, Handle<Transform> transform,
                           float halfLength, float radius);

  void SetHalfLength(float halfLength);
  float GetHalfLength() const { return m_halfLength; }

  void SetRadius(float radius);
  float GetRadius() const { return m_radius; }

  physics::Shape BuildLocalShape() const override;

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

private:
  float m_halfLength = 0.f;
  float m_radius = 0.f;
};
} // namespace zorynth

#endif // __CAPSULE_COLLIDER_COMPONENT
