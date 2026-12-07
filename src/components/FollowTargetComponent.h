#ifndef __FOLLOW_TARGET_COMPONENT
#define __FOLLOW_TARGET_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class Transform;

class FollowTargetComponent : public Component {
public:
  static constexpr float DefaultFrequency = 2.f;
  static constexpr float DefaultDamping = 0.7f;
  static constexpr float DefaultMaxDistance = 80.f;

  explicit FollowTargetComponent(Handle<Entity> owner);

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

  void SetTarget(Handle<const Transform> target);
  Handle<const Transform> GetTarget() const { return m_target; }

  void SetFrequency(float frequency);
  float GetFrequency() const { return m_frequency; }

  void SetDamping(float damping);
  float GetDamping() const { return m_damping; }

  void SetMaxDistance(float maxDistance);
  float GetMaxDistance() const { return m_maxDistance; }

  void Snap();

private:
  Handle<Transform> m_transform;
  Handle<const Transform> m_target;
  sf::Vector2f m_velocity{};
  float m_frequency = DefaultFrequency;
  float m_damping = DefaultDamping;
  float m_maxDistance = DefaultMaxDistance;
};
} // namespace zorynth

#endif // __FOLLOW_TARGET_COMPONENT
