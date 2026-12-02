#ifndef __CIRCLE_COLLIDER_COMPONENT
#define __CIRCLE_COLLIDER_COMPONENT

#include "components/ColliderComponent.h"

namespace zorynth {
class CircleColliderComponent : public ColliderComponent {
public:
  CircleColliderComponent(Handle<Entity> owner, Handle<Transform> transform,
                          float radius);

  void SetRadius(float radius);
  float GetRadius() const { return m_radius; }

  physics::Shape BuildLocalShape() const override;

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

private:
  float m_radius = 0.f;
};
} // namespace zorynth

#endif // __CIRCLE_COLLIDER_COMPONENT
