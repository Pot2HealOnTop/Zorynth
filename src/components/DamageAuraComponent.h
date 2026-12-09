#ifndef __DAMAGE_AURA_COMPONENT
#define __DAMAGE_AURA_COMPONENT

#include "abilities/Damage.h"
#include "components/StatsWatcher.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>
#include <cstdint>
#include <memory>

namespace zorynth {
class CircleShapeComponent;
class PhysicsManager;
class Transform;

class DamageAuraComponent : public Component {
public:
  static constexpr int MaxTargets = 64;

  explicit DamageAuraComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetTransform(Handle<Transform> transform);
  void SetShape(Handle<CircleShapeComponent> shape);
  void SetRadius(float radius);
  float GetRadius() const { return m_radius; }
  void SetInterval(sf::Time interval);
  sf::Time GetInterval() const { return m_interval; }
  Damage *GetDamage() { return m_damage.get(); }

private:
  void DamageTargetsAround();
  void RefreshShape();
  void ApplyRangeStat();

  Handle<Transform> m_transform;
  Handle<CircleShapeComponent> m_shape;
  std::unique_ptr<Damage> m_damage;
  std::uint32_t m_channelMask = 0;
  float m_radius = 100.f;
  float m_baseRadius = 100.f;
  StatsWatcher m_watcher;
  sf::Time m_interval = sf::seconds(1.f);
  sf::Time m_elapsed = sf::Time::Zero;
  PhysicsManager *m_physics = nullptr;
};
} // namespace zorynth

#endif // __DAMAGE_AURA_COMPONENT
