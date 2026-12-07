#ifndef __TARGET_SENSOR_COMPONENT
#define __TARGET_SENSOR_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/PhysicsQuery.h"
#include <SFML/System/Vector2.hpp>
#include <cstdint>

namespace zorynth {
class Transform;

class TargetSensorComponent : public Component {
public:
  static constexpr int MaxTargets = 32;

  explicit TargetSensorComponent(Handle<Entity> owner);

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

  void SetChannelMask(std::uint32_t mask) { m_channelMask = mask; }
  std::uint32_t GetChannelMask() const { return m_channelMask; }

  void SetCenteredOnParent(bool isCenteredOnParent) {
    m_isCenteredOnParent = isCenteredOnParent;
  }
  bool IsCenteredOnParent() const { return m_isCenteredOnParent; }

  Handle<const Transform> GetCenterTransform() const;
  sf::Vector2f GetCenter() const;
  int GetTargetCount() const { return m_targetCount; }
  const OverlapResult &GetTarget(int index) const;
  sf::Vector2f GetTargetPosition(int index) const;
  int FindNearest() const;

private:
  Handle<Transform> m_transform;
  bool m_isCenteredOnParent = false;
  float m_radius = 0.f;
  std::uint32_t m_channelMask = 0;
  OverlapResult m_targets[MaxTargets]{};
  int m_targetCount = 0;
};
} // namespace zorynth

#endif // __TARGET_SENSOR_COMPONENT
