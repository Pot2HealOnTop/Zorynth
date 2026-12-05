#ifndef __BOX_COLLIDER_COMPONENT
#define __BOX_COLLIDER_COMPONENT

#include "components/ColliderComponent.h"

namespace zorynth {
class BoxColliderComponent : public ColliderComponent {
public:
  explicit BoxColliderComponent(Handle<Entity> owner);
  void Describe(FieldVisitor &visitor) override;

  void SetHalfExtents(sf::Vector2f halfExtents);
  sf::Vector2f GetHalfExtents() const { return m_halfExtents; }

  physics::Shape BuildLocalShape() const override;

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

private:
  sf::Vector2f m_halfExtents{};
};
} // namespace zorynth

#endif // __BOX_COLLIDER_COMPONENT
