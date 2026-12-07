#ifndef __ORBIT_COMPONENT
#define __ORBIT_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Angle.hpp>

namespace zorynth {
class Transform;

class OrbitComponent : public Component {
public:
  explicit OrbitComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;
#ifdef ZORYNTH_DEBUG
  void DrawDebug(sf::RenderTarget &target) const override;
#endif

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  Handle<const Transform> GetTransform() const { return m_transform; }

  void SetRadius(float radius);
  float GetRadius() const { return m_radius; }

  void SetAngularSpeed(sf::Angle perSecond) { m_angularSpeed = perSecond; }
  sf::Angle GetAngularSpeed() const { return m_angularSpeed; }

  void SetFacingOffset(sf::Angle offset);
  sf::Angle GetFacingOffset() const { return m_facingOffset; }

  void SetAngle(sf::Angle angle);
  sf::Angle GetAngle() const { return m_angle; }

  void SetPaused(bool isPaused) { m_isPaused = isPaused; }
  bool IsPaused() const { return m_isPaused; }

private:
  void ApplyPose();

  Handle<Transform> m_transform;
  float m_radius = 0.f;
  sf::Angle m_angularSpeed = sf::Angle::Zero;
  sf::Angle m_facingOffset = sf::Angle::Zero;
  sf::Angle m_angle = sf::Angle::Zero;
  bool m_isPaused = false;
};
} // namespace zorynth

#endif // __ORBIT_COMPONENT
