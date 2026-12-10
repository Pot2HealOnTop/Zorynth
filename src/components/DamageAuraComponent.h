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
class AuraVisualComponent;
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
  void SetVisual(Handle<AuraVisualComponent> visual);
  void SetRadius(float radius);
  float GetRadius() const { return m_radius; }
  void SetInterval(sf::Time interval);
  sf::Time GetInterval() const { return m_interval; }
  void SetCycle(sf::Time activeDuration, sf::Time inactiveDuration);
  sf::Time GetActiveDuration() const { return m_activeDuration; }
  sf::Time GetInactiveDuration() const { return m_inactiveDuration; }
  bool IsActive() const { return m_isActive; }
  bool HasTargetAround() const;
  Damage *GetDamage() { return m_damage.get(); }

private:
  void DamageTargetsAround();
  void UpdateCycle(sf::Time elapsed);
  void SetActive(bool isActive);
  bool IsCyclic() const { return m_activeDuration > sf::Time::Zero; }
  void RefreshVisual();
  void ApplyRangeStat();

  Handle<Transform> m_transform;
  Handle<AuraVisualComponent> m_visual;
  std::unique_ptr<Damage> m_damage;
  std::uint32_t m_channelMask = 0;
  float m_radius = 100.f;
  float m_baseRadius = 100.f;
  StatsWatcher m_watcher;
  sf::Time m_interval = sf::seconds(1.f);
  sf::Time m_elapsed = sf::Time::Zero;
  sf::Time m_activeDuration = sf::Time::Zero;
  sf::Time m_inactiveDuration = sf::Time::Zero;
  sf::Time m_cycleElapsed = sf::Time::Zero;
  bool m_isActive = true;
  PhysicsManager *m_physics = nullptr;
};
} // namespace zorynth

#endif // __DAMAGE_AURA_COMPONENT
