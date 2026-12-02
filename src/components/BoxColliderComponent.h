#ifndef __BOX_COLLIDER_COMPONENT
#define __BOX_COLLIDER_COMPONENT

#include "components/ColliderComponent.h"

namespace zorynth {
class BoxColliderComponent : public ColliderComponent {
public:
  BoxColliderComponent(Handle<Entity> owner, Handle<Transform> transform,
                       sf::Vector2f halfExtents);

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
